#include "led_result.h"

const char *ledInitResultText(LedInitResult result)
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
const char *ledResultText(LedResult result)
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
