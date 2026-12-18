#pragma once

#include <OpenKNX.h>

// Maximum rate at which a status value is transmitted while it keeps changing (during a fade
// for dimmable values, or while a measured value keeps crossing its change threshold).
#define STATUS_SEND_RATE_MS 1000

// Per-value bookkeeping shared by every status output of the module (one instance per status KO).
struct StatusValueState
{
    float lastSent = 0.0f;        // last value actually transmitted (in scaled units, see sendValue)
    uint32_t cyclicTimer = 0;     // cyclic-send timer stamp
    uint32_t rateTimer = 0;       // rate-limit timer for change-driven sends
    bool wasInTransition = false; // edge detector: was the value fading on the previous loop?
    bool primed = false;          // has lastSent been written at least once?
    bool firstInterval = false;   // transition started, no intermediate value sent yet
};

// One consistent status-feedback mechanism for the whole OFM-LedModule (brightness, colour
// temperature, RGB/HSV, current, power, supply voltage, temperature, totals, ...).
namespace StatusOutput
{
    // Status feedback for a scalar value.
    //   - A change is transmitted when it exceeds the thresholds (minChangePercent relative +
    //     minChangeAbsolute absolute, both in scaled units), rate-limited to one telegram per
    //     rateLimitMS. Pass 0 thresholds to send on any change.
    //   - For values that fade to a target (pass inTransition = true while fading), the exact
    //     final value is always transmitted once when the transition completes, even if a
    //     threshold would have suppressed it. The first intermediate value is only sent after
    //     1.5 x rateLimitMS, so a fade up to that length sends just the end value.
    //     Continuously measured values pass inTransition = false.
    //   - Cyclic sending (cyclicTimeMS) is independent of the above.
    //   - scale multiplies the value for change detection so small analogue values keep
    //     resolution (e.g. 1000 -> milli-units); the thresholds are expressed in those scaled units.
    //   - Non-transmitting paths refresh the internal KO value (valueNoSend) so a GroupValueRead
    //     is always correct. gateSend = false keeps the value/baseline current without putting it
    //     on the bus (e.g. colour/temperature while the lamp is off).
    template <typename T>
    void sendValue(GroupObject &ko, Dpt dpt, bool enabled, bool inTransition, T value,
                   StatusValueState &state, uint32_t cyclicTimeMS,
                   float minChangePercent, float minChangeAbsolute, uint32_t rateLimitMS,
                   bool gateSend = true, float scale = 1.0f)
    {
        if (!enabled)
        {
            ko.valueNoSend(value, dpt);
            return;
        }

        const float scaledValue = (float)value * scale;
        const bool justStarted = inTransition && !state.wasInTransition;
        const bool justSettled = state.wasInTransition && !inTransition;
        state.wasInTransition = inTransition;

        // Start the rate-limit clock when a transition begins, so the first intermediate value is
        // only sent after 1.5 x rateLimitMS: a fade up to that length emits just the end value
        // (no race between the rate limit and a fade of exactly rateLimitMS), while a longer
        // fade emits further intermediates every rateLimitMS.
        if (justStarted)
        {
            state.rateTimer = delayTimerInit();
            state.firstInterval = true;
        }
        const uint32_t rateWaitMS = (inTransition && state.firstInterval) ? rateLimitMS + rateLimitMS / 2 : rateLimitMS;

        const bool changed = !state.primed || scaledValue != state.lastSent;
        const float diff = scaledValue >= state.lastSent ? scaledValue - state.lastSent : state.lastSent - scaledValue;

        bool sent = false;
        if (justSettled && gateSend && changed)
        {
            // guaranteed exact endpoint once a transition completes
            ko.value(value, dpt);
            sent = true;
        }
        else if (gateSend && changed && (rateLimitMS == 0 || delayCheckMillis(state.rateTimer, rateWaitMS)))
        {
            const bool changedEnough = !state.primed ||
                                       ((minChangePercent <= 0.0f || diff >= state.lastSent * minChangePercent / 100.0f) &&
                                        diff >= minChangeAbsolute);
            if (changedEnough)
            {
                ko.value(value, dpt);
                sent = true;
            }
        }

        if (sent)
        {
            state.lastSent = scaledValue;
            state.primed = true;
            state.rateTimer = delayTimerInit();
            state.firstInterval = false;
        }
        else
            ko.valueNoSend(value, dpt);

        if (cyclicTimeMS > 0 && delayCheckMillis(state.cyclicTimer, cyclicTimeMS))
        {
            if (gateSend)
                ko.value(value, dpt);
            else
                ko.valueNoSend(value, dpt);
            state.lastSent = scaledValue;
            state.primed = true;
            state.cyclicTimer = delayTimerInit();
        }
    }

    // Binary on/off status: transmit immediately when the state flips, plus optional cyclic send.
    inline void sendSwitch(GroupObject &ko, bool enabled, bool stateOn, uint32_t cyclicTimeMS, uint32_t &cyclicTimer)
    {
        if (!enabled)
            return;

        if ((bool)ko.value(DPT_State) != stateOn)
            ko.value(stateOn, DPT_State);

        if (cyclicTimeMS > 0 && delayCheckMillis(cyclicTimer, cyclicTimeMS))
        {
            ko.value(stateOn, DPT_State);
            cyclicTimer = delayTimerInit();
        }
    }
} // namespace StatusOutput
