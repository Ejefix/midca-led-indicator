#pragma once
#include <cstdint>

/*
 * LedInitResult — result of ledAPI::init().
 *
 * Only LED-related errors (RMT and the blink task). Ok == 0.
 */
enum class LedInitResult : uint8_t
{
    Ok = 0,
    PinConfigFailed,    // failed to configure the pin
    RmtCreateFailed,    // failed to create the RMT strip
    LedTaskCreateFailed, // failed to create the blink task
    CoreError           // invalid core (only 0 or 1)
};

/* Error text for logs. */
const char *ledInitResultText(LedInitResult result);

/*
 * LedResult — result of a ledAPI::apply() call.
 *
 * Ok == 0. Higher-priority patterns are not overridden, which is reported as
 * PriorityIgnored (not an error).
 */
enum class LedResult : uint8_t
{
    Ok = 0,
    NotReady,       // init() was not called or the LED is not up
    PriorityIgnored // a higher-priority pattern is active
};

/* Error text for logs. */
const char *ledResultText(LedResult result);
