#include "led_api.h"

#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * LED component demo: an extended set of test blink patterns.
 *
 * The run loops forever, printing every test name and the ledAPI::apply()
 * result to the serial log, so the log shows exactly which pattern was applied.
 *
 *   1) steady light of every colour;
 *   2) interval codes (long / short blinks);
 *   3) brightness breathing with different periods and ranges;
 *   4) rhythm via setLongMs()/setShortMs(), including the minimum values;
 *   5) priorities and durationMs: a high priority overrides a low one and
 *      releases itself, returning to the last default (priority One) pattern;
 *   6) off().
 *
 * The core is given explicitly (0 or 1).
 */
namespace
{
    constexpr int mLedCore = 0;

    // Steady light (no blinks).
    LedPattern steady(LedColor color, uint8_t brightness = 30,
                      LedColorPriority priority = LedColorPriority::Two)
    {
        LedPattern p;
        p.color = color;
        p.brightness = brightness;
        p.priority = priority;
        return p;
    }

    // Interval blink: long long blinks + short short blinks.
    LedPattern blinkPattern(LedColor color, uint8_t brightness, uint8_t longBlinks,
                            uint8_t shortBlinks,
                            LedColorPriority priority = LedColorPriority::Two,
                            uint32_t durationMs = 0)
    {
        LedPattern p;
        p.color = color;
        p.brightness = brightness;
        p.longBlinks = longBlinks;
        p.shortBlinks = shortBlinks;
        p.priority = priority;
        p.durationMs = durationMs;
        return p;
    }

    // Brightness breathing: low..high with period periodMs.
    LedBrightnessPattern breathe(LedColor color, uint8_t low, uint8_t high,
                                 uint32_t periodMs,
                                 LedColorPriority priority = LedColorPriority::Two,
                                 uint32_t durationMs = 0)
    {
        LedBrightnessPattern p;
        p.color = color;
        p.brightnessLow = low;
        p.brightnessHigh = high;
        p.periodMs = periodMs;
        p.priority = priority;
        p.durationMs = durationMs;
        return p;
    }

    void run(const char *name, const LedPattern &pattern, uint32_t ms)
    {
        const LedResult res = ledAPI::apply(pattern);
        std::printf("[LED] %s -> %s\n", name, ledResultText(res));
        std::fflush(stdout);
        vTaskDelay(pdMS_TO_TICKS(ms));
    }

    void run(const char *name, const LedBrightnessPattern &pattern, uint32_t ms)
    {
        const LedResult res = ledAPI::apply(pattern);
        std::printf("[LED] %s -> %s\n", name, ledResultText(res));
        std::fflush(stdout);
        vTaskDelay(pdMS_TO_TICKS(ms));
    }
} // namespace

extern "C" void app_main(void)
{
    if (ledAPI::init(48, mLedCore) != LedInitResult::Ok)
    {
        std::printf("[LED] indicator did not initialize\n");
        return;
    }

    std::printf("[LED] ready, test loop\n");
    std::fflush(stdout);

    for (;;)
    {
        // ---------------------------------------------------------------
        // 1. Steady light of every colour (30%).
        // ---------------------------------------------------------------
        std::printf("[LED] --- 1. steady colours, 30%% ---\n");
        run("steady: red", steady(LedColor::Red), 1000);
        run("steady: green", steady(LedColor::Green), 1000);
        run("steady: blue", steady(LedColor::Blue), 1000);
        run("steady: yellow", steady(LedColor::Yellow), 1000);
        run("steady: orange", steady(LedColor::Orange), 1000);
        run("steady: white", steady(LedColor::White), 1000);
        run("steady: cyan", steady(LedColor::Cyan), 1000);
        run("steady: magenta", steady(LedColor::Magenta), 1000);
        run("steady: purple", steady(LedColor::Purple), 1000);

        // ---------------------------------------------------------------
        // 2. Interval codes (long / short blinks).
        // ---------------------------------------------------------------
        std::printf("[LED] --- 2. interval codes ---\n");
        run("1 long, red 30%", blinkPattern(LedColor::Red, 30, 1, 0), 3500);
        run("2 short, green 30%", blinkPattern(LedColor::Green, 30, 0, 2), 3000);
        run("2 long + 2 short, blue 30%", blinkPattern(LedColor::Blue, 30, 2, 2), 7000);
        run("3 long + 1 short, orange 50%", blinkPattern(LedColor::Orange, 50, 3, 1), 8000);
        run("4 long + 3 short, white 30%", blinkPattern(LedColor::White, 30, 4, 3), 11000);

        // ---------------------------------------------------------------
        // 3. Brightness breathing: different colours, ranges and periods.
        // ---------------------------------------------------------------
        std::printf("[LED] --- 3. brightness breathing ---\n");
        run("breath: green 10..30%, 1000 ms", breathe(LedColor::Green, 10, 30, 1000), 4000);
        run("breath: green 1..15%, 1000 ms (dim)",
            breathe(LedColor::Green, 1, 15, 1000), 4000);
        run("breath: blue 5..50%, 600 ms", breathe(LedColor::Blue, 5, 50, 600), 4000);
        run("breath: red 20..80%, 2000 ms", breathe(LedColor::Red, 20, 80, 2000), 6000);
        run("breath: white 1..10%, 800 ms", breathe(LedColor::White, 1, 10, 800), 4000);

        // ---------------------------------------------------------------
        // 4. Rhythm via setLongMs()/setShortMs().
        // ---------------------------------------------------------------
        std::printf("[LED] --- 4. rhythm via setLongMs/setShortMs ---\n");
        std::printf("[LED] rhythm: long=800, short=200\n");
        ledAPI::setLongMs(800);
        ledAPI::setShortMs(200);
        run("rhythm 800/200: 1 long + 1 short, red",
            blinkPattern(LedColor::Red, 30, 1, 1), 5000);

        std::printf("[LED] rhythm: long=1200, short=300\n");
        ledAPI::setLongMs(1200);
        ledAPI::setShortMs(300);
        run("rhythm 1200/300: 1 long, green",
            blinkPattern(LedColor::Green, 30, 1, 0), 5000);

        std::printf("[LED] rhythm: long=400, short=150 (minimums)\n");
        ledAPI::setLongMs(400);
        ledAPI::setShortMs(150);
        run("rhythm 400/150: 2 long + 2 short, blue",
            blinkPattern(LedColor::Blue, 30, 2, 2), 4500);

        // Restore the default values.
        ledAPI::setLongMs(800);
        ledAPI::setShortMs(280);

        // ---------------------------------------------------------------
        // 5. Priorities and durationMs.
        // ---------------------------------------------------------------
        std::printf("[LED] --- 5. priorities and durationMs ---\n");

        // Reset currentPriority to One: a temporary high pattern expires.
        run("reset: red 1 long, priority Three, 1.5 s",
            blinkPattern(LedColor::Red, 30, 1, 0, LedColorPriority::Three, 1500), 2500);

        // Default pattern (priority One) — green steady; it is remembered
        // as lastDefault and shown again after the high priority is released.
        run("default: green steady, priority One",
            steady(LedColor::Green, 15, LedColorPriority::One), 700);

        const LedResult highRes = ledAPI::apply(
            blinkPattern(LedColor::Red, 30, 2, 1, LedColorPriority::Three, 3000));
        std::printf("[LED] high priority: red 2+1, priority Three, 3 s -> %s\n",
                    ledResultText(highRes));
        std::fflush(stdout);

        // A low priority during the high one must be ignored.
        const LedResult lowRes = ledAPI::apply(steady(LedColor::Blue, 30, LedColorPriority::One));
        std::printf("[LED] low priority during high: blue -> %s (expect PriorityIgnored)\n",
                    ledResultText(lowRes));
        std::fflush(stdout);
        vTaskDelay(pdMS_TO_TICKS(4500)); // 3 s of high + fallback to green

        std::printf("[LED] after high expires, green (lastDefault) must come back\n");
        std::fflush(stdout);
        vTaskDelay(pdMS_TO_TICKS(1000));

        // Now currentPriority is One again — off() must turn the LED off.
        const LedResult offRes = ledAPI::off();
        std::printf("[LED] off() -> %s\n", ledResultText(offRes));
        std::fflush(stdout);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}
