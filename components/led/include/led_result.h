#pragma once
#include <cstdint>

/*
 * LedInitResult — result of led::init().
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
inline const char *ledInitResultText(LedInitResult result)
{
    switch (result)
    {
    case LedInitResult::Ok:
        return "Ok";
    case LedInitResult::PinConfigFailed:
        return "PinConfigFailed";
    case LedInitResult::RmtCreateFailed:
        return "RmtCreateFailed";
    case LedInitResult::LedTaskCreateFailed:
        return "LedTaskCreateFailed";
    case LedInitResult::CoreError:
        return "CoreError";
    default:
        return "Unknown";
    }
}

/*
 * LedResult — result of a led::apply() call.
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
inline const char *ledResultText(LedResult result)
{
    switch (result)
    {
    case LedResult::Ok:
        return "Ok";
    case LedResult::NotReady:
        return "NotReady";
    case LedResult::PriorityIgnored:
        return "PriorityIgnored";
    default:
        return "Unknown";
    }
}
