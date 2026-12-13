#include "led_api.h"

/*
 * Мост между C++-фасадом (namespace ledAPI) и драйвером StatusLed.
 * Никакой логики здесь нет — только вызовы методов.
 */

namespace
{
    StatusLed *gLed = nullptr;
} // namespace

namespace ledAPI
{
    LedInitResult init(int gpio, int core)
    {
        if (gLed != nullptr)
        {
            delete gLed; // остановит задачу и удалит strip
            gLed = nullptr;
        }
        gLed = new StatusLed{gpio};
        return gLed->init(core);
    }

    LedResult apply(const LedPattern &pattern)
    {
        return (gLed != nullptr) ? gLed->apply(pattern) : LedResult::NotReady;
    }

    LedResult apply(const LedBrightnessPattern &pattern)
    {
        return (gLed != nullptr) ? gLed->apply(pattern) : LedResult::NotReady;
    }

    LedResult setLongMs(uint32_t ms)
    {
        if (gLed == nullptr)
        {
            return LedResult::NotReady;
        }

        gLed->setLongMs(ms);
        return LedResult::Ok;
    }

    LedResult setShortMs(uint32_t ms)
    {
        if (gLed == nullptr)
        {
            return LedResult::NotReady;
        }

        gLed->setShortMs(ms);
        return LedResult::Ok;
    }

    LedResult off()
    {
        if (gLed == nullptr)
        {
            return LedResult::NotReady;
        }

        return gLed->apply(LedPattern{});
    }
} // namespace ledAPI
