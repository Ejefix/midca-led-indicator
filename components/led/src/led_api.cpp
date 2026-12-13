#include "led_api.h"

#include <cstdio>
#include <cstdlib>

/*
 * Мост между C++-фасадом (namespace ledAPI) и драйвером StatusLed.
 * Никакой логики здесь нет — только вызовы методов.
 */

namespace
{
    StatusLed *gLed = nullptr;

    /*
     * Программная ошибка: API вызван до init(). Такого билда быть не должно,
     * поэтому не возвращаем «ошибку», а останавливаем прошивку.
     */
    [[noreturn]] void fatalNotInitialized(const char *function)
    {
        std::printf("[LED] FATAL: %s() called before ledAPI::init()\n", function);
        std::fflush(stdout);
        std::abort();
    }

    void requireInitialized(const char *function)
    {
        if (gLed == nullptr)
        {
            fatalNotInitialized(function);
        }
    }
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

        const LedInitResult result = gLed->init(core);
        if (result != LedInitResult::Ok)
        {
            // Неудачный init не должен оставлять «полуживой» объект: следующий
            // вызов API обязан упасть, а не работать с мусором.
            delete gLed;
            gLed = nullptr;
        }

        return result;
    }

    LedResult apply(const LedPattern &pattern)
    {
        requireInitialized("ledAPI::apply");
        return gLed->apply(pattern);
    }

    LedResult apply(const LedBrightnessPattern &pattern)
    {
        requireInitialized("ledAPI::apply");
        return gLed->apply(pattern);
    }

    void setLongMs(uint32_t ms)
    {
        requireInitialized("ledAPI::setLongMs");
        gLed->setLongMs(ms);
    }

    void setShortMs(uint32_t ms)
    {
        requireInitialized("ledAPI::setShortMs");
        gLed->setShortMs(ms);
    }

    LedResult off()
    {
        requireInitialized("ledAPI::off");
        return gLed->apply(LedPattern{});
    }
} // namespace ledAPI
