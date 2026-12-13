#include "status_led.h"

#include <cstdio>
#include <cstdlib>

namespace
{
    /* Сбой драйвера индикатора: сигнал больше не соответствует состоянию,
     * поэтому прошивка останавливается, а не мигает «как получится». */
    [[noreturn]] void fatalLed(const char *what)
    {
        std::printf("[LED] FATAL: %s\n", what);
        std::fflush(stdout);
        std::abort();
    }

    // Разрешение RMT: 10 МГц достаточно для WS2812 (бит ~1.25 мкс).
    constexpr uint32_t kRmtResolutionHz = 10 * 1000 * 1000;

    // Базовый ритм мигания, если в образце timeMs == 0.
    constexpr uint32_t kLedBlinkOnMs = 150;
    constexpr uint32_t kLedBlinkOffMs = 250;

    // Соответствие «имя цвета → RGB» (WS2812).
    struct LedRgb
    {
        uint8_t r;
        uint8_t g;
        uint8_t b;
    };

    LedRgb ledRgbFor(LedColor color)
    {
        switch (color)
        {
        case LedColor::Red:
            return {255, 0, 0};
        case LedColor::Green:
            return {0, 255, 0};
        case LedColor::Blue:
            return {0, 0, 255};
        case LedColor::Yellow:
            return {255, 220, 0};
        case LedColor::Orange:
            return {255, 90, 0};
        case LedColor::White:
            return {255, 255, 255};
        case LedColor::Cyan:
            return {0, 255, 255};
        case LedColor::Magenta:
            return {255, 0, 255};
        case LedColor::Purple:
            return {140, 0, 255};
        case LedColor::Off:
        default:
            return {0, 0, 0};
        }
    }

    constexpr UBaseType_t kLedPriority = 1;
    constexpr uint32_t kLedTaskStack = 3072;

    // Дошло ли время тика (с учётом переполнения счётчика).
    bool timeReached(TickType_t due)
    {
        return (due != 0) && (static_cast<int32_t>(xTaskGetTickCount() - due) >= 0);
    }

    // Масштабирование канала по яркости в процентах (0..100).
    uint8_t scale(uint8_t value, uint8_t percent)
    {
        if (percent == 0)
        {
            return 0;
        }
        if (percent > 100)
        {
            percent = 100;
        }
        return static_cast<uint8_t>((static_cast<uint16_t>(value) * percent) / 100);
    }
    // Сравнение ТОЛЬКО рисунка: приоритет и окно времени проверяются отдельно,
    // потому что один и тот же рисунок с новым окном — это обновление времени,
    // а не повтор (например, продлить окно поиска).
    bool sameVisual(const LedPattern &a, const LedPattern &b)
    {
        return (a.color == b.color) &&
               (a.brightness == b.brightness) &&
               (a.longBlinks == b.longBlinks) &&
               (a.shortBlinks == b.shortBlinks) &&
               (a.timeMs == b.timeMs);
    }

    bool sameVisual(const LedBrightnessPattern &a, const LedBrightnessPattern &b)
    {
        return (a.color == b.color) &&
               (a.brightnessLow == b.brightnessLow) &&
               (a.brightnessHigh == b.brightnessHigh) &&
               (a.periodMs == b.periodMs);
    }
} // namespace

StatusLed::StatusLed(int gpio, uint32_t maxLeds) : pin{gpio}, leds{maxLeds}
{
}

StatusLed::~StatusLed()
{
    running = false;
    if (task != nullptr)
    {
        xTaskNotifyGive(task);
        vTaskDelay(pdMS_TO_TICKS(100));
        if (task != nullptr)
        {
            vTaskDelete(task);
            task = nullptr;
        }
    }

    if (strip != nullptr)
    {
        led_strip_clear(strip);
        led_strip_del(strip);
        strip = nullptr;
    }
    ready = false;
}

LedInitResult StatusLed::init(int core)
{
    if (ready)
    {
        return LedInitResult::Ok;
    }
    if ((core != 0) && (core != 1) && (core != tskNO_AFFINITY))
    {
        return LedInitResult::CoreError;
    }
    led_strip_config_t cfg{};
    cfg.strip_gpio_num = pin;
    cfg.max_leds = leds;
    cfg.led_model = LED_MODEL_WS2812;
    cfg.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;
    cfg.flags.invert_out = false;

    led_strip_rmt_config_t rmt{};
    rmt.resolution_hz = kRmtResolutionHz;
    rmt.mem_block_symbols = 0;
    rmt.flags.with_dma = false;

    const esp_err_t err = led_strip_new_rmt_device(&cfg, &rmt, &strip);
    if (err != ESP_OK)
    {
        std::printf("[LED] led_strip_new_rmt_device: %s\n", esp_err_to_name(err));
        strip = nullptr;
        return LedInitResult::RmtCreateFailed;
    }

    // Погашено до первого apply(): никакой «магии» по умолчанию.
    led_strip_clear(strip);

    ready = true;
    running = true;
    if (xTaskCreatePinnedToCore(&blinkTaskEntry, "statusLed", kLedTaskStack, this, kLedPriority,
                                &task, core) != pdPASS)
    {
        std::printf("[LED] не удалось создать задачу мигания\n");
        task = nullptr;
        running = false;
        ready = false;
        led_strip_del(strip);
        strip = nullptr;
        return LedInitResult::LedTaskCreateFailed;
    }

    return LedInitResult::Ok;
}

LedResult StatusLed::apply(const LedPattern &newPattern)
{
    if (!ready || strip == nullptr)
    {
        return LedResult::NotReady;
    }

    taskENTER_CRITICAL(&mux);

    // Повтор без нового окна времени: рисунок и приоритет те же — не трогаем,
    // иначе повторный apply() перезапустит фазу мигания и диод замрёт.
    // Вызов с durationMs > 0 — это обновление времени (продлить окно поиска),
    // его пропускаем: он обновит releaseAt и разбудит задачу.
    if (!brightnessMode && (newPattern.durationMs == 0) &&
        (newPattern.priority == currentPriority) && sameVisual(pattern, newPattern))
    {
        taskEXIT_CRITICAL(&mux);
        return LedResult::Ok;
    }

    // Низкий приоритет не перебивает высокий.
    if (newPattern.priority < currentPriority)
    {
        taskEXIT_CRITICAL(&mux);
        return LedResult::PriorityIgnored;
    }

    // Запоминаем образец «дефолтного» уровня: к нему вернёмся после отпускания.
    if (newPattern.priority == LedColorPriority::One)
    {
        lastDefault = newPattern;
    }

    pattern = newPattern;
    brightnessMode = false;
    currentPriority = newPattern.priority;
    releaseAt = (newPattern.durationMs > 0)
                    ? (xTaskGetTickCount() + pdMS_TO_TICKS(newPattern.durationMs))
                    : 0;

    taskEXIT_CRITICAL(&mux);

    if (task != nullptr)
    {
        xTaskNotifyGive(task); // разбудить: образец изменился
    }
    return LedResult::Ok;
}

LedResult StatusLed::apply(const LedBrightnessPattern &newPattern)
{
    if (!ready || strip == nullptr)
    {
        return LedResult::NotReady;
    }

    taskENTER_CRITICAL(&mux);

    // То же, что в apply(LedPattern): повтор без окна времени — no-op,
    // вызов с durationMs > 0 обновляет время жизни.
    if (brightnessMode && (newPattern.durationMs == 0) &&
        (newPattern.priority == currentPriority) && sameVisual(brightPattern, newPattern))
    {
        taskEXIT_CRITICAL(&mux);
        return LedResult::Ok;
    }

    // Низкий приоритет не перебивает высокий.
    if (newPattern.priority < currentPriority)
    {
        taskEXIT_CRITICAL(&mux);
        return LedResult::PriorityIgnored;
    }

    brightPattern = newPattern;
    brightnessMode = true;
    currentPriority = newPattern.priority;
    releaseAt = (newPattern.durationMs > 0)
                    ? (xTaskGetTickCount() + pdMS_TO_TICKS(newPattern.durationMs))
                    : 0;

    taskEXIT_CRITICAL(&mux);

    if (task != nullptr)
    {
        xTaskNotifyGive(task); // разбудить: образец изменился
    }
    return LedResult::Ok;
}

void StatusLed::setLongMs(uint32_t ms)
{
    taskENTER_CRITICAL(&mux);
    longMs_ = ms;
    taskEXIT_CRITICAL(&mux);

    if (task != nullptr)
    {
        xTaskNotifyGive(task); // разбудить: настройки изменились
    }
}

void StatusLed::setShortMs(uint32_t ms)
{
    taskENTER_CRITICAL(&mux);
    shortMs_ = ms;
    taskEXIT_CRITICAL(&mux);

    if (task != nullptr)
    {
        xTaskNotifyGive(task);
    }
}

void StatusLed::showColor(uint8_t r, uint8_t g, uint8_t b)
{
    if (strip == nullptr)
    {
        fatalLed("showColor(): strip is null");
    }

    esp_err_t err = led_strip_set_pixel(strip, 0, r, g, b);
    if (err == ESP_OK)
    {
        err = led_strip_refresh(strip);
    }
    if (err != ESP_OK)
    {
        std::printf("[LED] strip error: %s\n", esp_err_to_name(err));
        fatalLed("showColor(): RMT strip failed");
    }
}

void StatusLed::showCurrent()
{
    LedColor color;
    uint8_t brightness;

    taskENTER_CRITICAL(&mux);
    color = pattern.color;
    brightness = pattern.brightness;
    taskEXIT_CRITICAL(&mux);

    const LedRgb rgb = ledRgbFor(color);
    showColor(scale(rgb.r, brightness), scale(rgb.g, brightness), scale(rgb.b, brightness));
}

void StatusLed::showBrightness(LedColor color, uint8_t percent)
{
    const LedRgb rgb = ledRgbFor(color);
    showColor(scale(rgb.r, percent), scale(rgb.g, percent), scale(rgb.b, percent));
}

void StatusLed::blinkTaskEntry(void *arg)
{
    static_cast<StatusLed *>(arg)->blinkTask();
}

void StatusLed::blinkTask()
{
    while (running)
    {
        LedPattern current;
        LedBrightnessPattern bright;
        bool brightMode = false;
        TickType_t due = 0;
        uint32_t longCfg = 0;
        uint32_t shortCfg = 0;

        taskENTER_CRITICAL(&mux);
        current = pattern;
        bright = brightPattern;
        brightMode = brightnessMode;
        due = releaseAt;
        longCfg = longMs_;
        shortCfg = shortMs_;
        taskEXIT_CRITICAL(&mux);

        // Высокий приоритет истёк — отпускаем, возвращаемся к дефолтному образцу.
        if (timeReached(due))
        {
            taskENTER_CRITICAL(&mux);
            if (releaseAt == due)
            {
                pattern = lastDefault;
                brightnessMode = false;
                currentPriority = LedColorPriority::One;
                releaseAt = 0;
                current = pattern;
                brightMode = false;
            }
            taskEXIT_CRITICAL(&mux);
        }

        // Режим «моргать яркостью»: один цвет, без выключения в 0 и без пауз.
        if (brightMode)
        {
            if (bright.color == LedColor::Off)
            {
                led_strip_clear(strip);
                ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
                continue;
            }

            const uint32_t halfMs = (bright.periodMs > 0) ? (bright.periodMs / 2) : 500;
            bool high = false;

            for (;;)
            {
                if (ulTaskNotifyTake(pdTRUE, 0) > 0)
                {
                    break;
                }
                if (timeReached(due))
                {
                    break;
                }

                showBrightness(bright.color, high ? bright.brightnessHigh : bright.brightnessLow);
                vTaskDelay(pdMS_TO_TICKS(halfMs));
                high = !high;
            }
            continue;
        }

        // Нечего показывать — гасим и ждём нового образца.
        if ((current.color == LedColor::Off) || (current.brightness == 0))
        {
            led_strip_clear(strip);
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
            continue;
        }

        // Гореть постоянно, но проснуться к моменту отпускания приоритета.
        if ((current.longBlinks == 0) && (current.shortBlinks == 0))
        {
            showCurrent();
            TickType_t waitTicks = portMAX_DELAY;
            if (due != 0)
            {
                const int32_t remain = static_cast<int32_t>(due - xTaskGetTickCount());
                waitTicks = pdMS_TO_TICKS(remain > 0 ? static_cast<uint32_t>(remain) : 1);
            }
            ulTaskNotifyTake(pdTRUE, waitTicks);
            continue;
        }

        // Времена горения: настройки класса (setLongMs/setShortMs), иначе из pattern.
        const uint32_t longOn = (longCfg > 0) ? longCfg
                                              : ((current.timeMs > 0) ? current.timeMs : kLedBlinkOnMs);
        const uint32_t shortOn = (shortCfg > 0) ? shortCfg
                                                : ((current.timeMs > 0) ? (current.timeMs / 3) : (kLedBlinkOnMs / 2));
        bool changed = false;

        for (uint8_t i = 0; (i < current.longBlinks) && !changed; ++i)
        {
            if (ulTaskNotifyTake(pdTRUE, 0) > 0)
            {
                changed = true;
                break;
            }
            showCurrent();
            vTaskDelay(pdMS_TO_TICKS(longOn));
            led_strip_clear(strip);
            vTaskDelay(pdMS_TO_TICKS(longOn));
        }

        // Пауза после длинных морганий — чуть длиннее обычного промежутка,
        // чтобы группа длинных визуально отделялась от коротких.
        if (!changed && (current.longBlinks > 0))
        {
            vTaskDelay(pdMS_TO_TICKS(longOn));
        }

        for (uint8_t i = 0; (i < current.shortBlinks) && !changed; ++i)
        {
            if (ulTaskNotifyTake(pdTRUE, 0) > 0)
            {
                changed = true;
                break;
            }
            showCurrent();
            vTaskDelay(pdMS_TO_TICKS(shortOn));
            led_strip_clear(strip);
            vTaskDelay(pdMS_TO_TICKS(shortOn));
        }

        if (changed)
        {
            continue;
        }

        // Пауза между сериями, но не дольше, чем до момента отпускания приоритета.
        TickType_t pauseTicks = pdMS_TO_TICKS((current.timeMs > 0) ? current.timeMs : kLedBlinkOffMs);
        if (due != 0)
        {
            const int32_t remain = static_cast<int32_t>(due - xTaskGetTickCount());
            const TickType_t remainTicks = pdMS_TO_TICKS(remain > 0 ? static_cast<uint32_t>(remain) : 1);
            if (remainTicks < pauseTicks)
            {
                pauseTicks = remainTicks;
            }
        }
        ulTaskNotifyTake(pdTRUE, pauseTicks);
    }

    task = nullptr;
    vTaskDelete(nullptr);
}
