#include "led.h"

#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Демо компонента led:
 *  - настройки времён горения (setLongMs / setShortMs);
 *  - образец мигания интервалами (длинные + короткие);
 *  - образец мигания яркостью (10% / 30%) одним цветом, без пауз.
 */
extern "C" void app_main(void)
{
    if (led::init() != LedInitResult::Ok)
    {
        std::printf("[LED] индикатор не инициализировался\n");
        return;
    }

    // Времена горения: длинное 500 мс, короткое 150 мс.
    led::setLongMs(500);
    led::setShortMs(150);

    std::printf("[LED] готов ( long = 500, short = 150)\n");

    // 1) 1 длинное + 2 коротких, синий.
    LedPattern blinks;
    blinks.color = LedColor::Blue;
    blinks.brightness = 30;
    blinks.longBlinks = 1;
    blinks.shortBlinks = 2;
    blinks.timeMs = 300;
    blinks.priority = LedColorPriority::Two;

    // 2) моргать яркостью 10% / 30%, зелёный, без пауз.
    LedBrightnessPattern breathe;
    breathe.color = LedColor::Green;
    breathe.brightnessLow = 10;
    breathe.brightnessHigh = 30;
    breathe.periodMs = 1000;
    breathe.priority = LedColorPriority::Two;

    LedBrightnessPattern breathe1;
    breathe.color = LedColor::Yellow;
    breathe.brightnessLow = 10;
    breathe.brightnessHigh = 30;
    breathe.periodMs = 2000;
    breathe.priority = LedColorPriority::Two;

    for (;;)
    {
        led::apply(blinks);
        vTaskDelay(pdMS_TO_TICKS(6000));

        led::apply(breathe);
        vTaskDelay(pdMS_TO_TICKS(6000));
        led::apply(breathe1);
        vTaskDelay(pdMS_TO_TICKS(6000));
    }
}
