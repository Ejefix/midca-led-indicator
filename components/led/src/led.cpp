#include "led.h"

/*
 * Мост между C++-фасадом (namespace led) и драйвером StatusLed.
 * Никакой логики здесь нет — только вызовы методов.
 */

namespace
{
    StatusLed *gLed = nullptr;
} // namespace

namespace led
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

    void setLongMs(uint32_t ms)
    {
        if (gLed != nullptr)
        {
            gLed->setLongMs(ms);
        }
    }

    void setShortMs(uint32_t ms)
    {
        if (gLed != nullptr)
        {
            gLed->setShortMs(ms);
        }
    }

    void off()
    {
        if (gLed != nullptr)
        {
            gLed->apply(LedPattern{});
        }
    }
} // namespace led
