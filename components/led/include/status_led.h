#pragma once
#include <cstdint>

#include "led_result.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"

/*
 * LedColor — ЦветСветодиода.
 *
 * Назначение: имена цветов, которые физически умеет показывать WS2812.
 * Это часть интерфейса драйвера, а не настройка: какие цвета использовать
 * и когда — решает вызывающий код.
 */
enum class LedColor : uint8_t
{
    Off = 0,
    Red,
    Green,
    Blue,
    Yellow,
    Orange,
    White,
    Cyan,
    Magenta,
    Purple
};

/*
 * LedColorPriority — ПриоритетСвечения.
 *
 * Чем выше значение, тем важнее образец. Пока держится высокий приоритет,
 * низкие его не перебивают. По истечении durationMs высокий приоритет
 * отпускается сам, и снова виден последний «дефолтный» образец.
 */
enum class LedColorPriority : uint8_t
{
    One = 0,
    Two = 1,
    Three = 2,
    Four = 3,
    Five = 4
};

/*
 * LedPattern — образец мигания ИНТЕРВАЛАМИ.
 *
 * Описывает: цвет, яркость, число длинных и коротких морганий, время
 * горения, приоритет и время удержания. Никаких яркостных «переливов» —
 * только включение/выключение.
 */
struct LedPattern
{
    LedColor color{LedColor::Off};
    uint8_t brightness{0};  // 0..100 % — яркость
    uint8_t longBlinks{0};  // число длинных морганий
    uint8_t shortBlinks{0}; // число коротких морганий
    uint32_t timeMs{300};   // время горения: длинное = timeMs, короткое = timeMs/3
    LedColorPriority priority{LedColorPriority::One};
    uint32_t durationMs{0}; // 0 = держать, пока не заменят/отпустят
};

/*
 * LedBrightnessPattern — образец мигания ТОЛЬКО ЯРКОСТЬЮ.
 *
 * Один цвет, без выключения в 0 и без пауз: яркость плавно (шагом) меняется
 * между brightnessLow и brightnessHigh с периодом periodMs.
 */
struct LedBrightnessPattern
{
    LedColor color{LedColor::Off};
    uint8_t brightnessLow{0};  // 0..100 %
    uint8_t brightnessHigh{0}; // 0..100 %
    uint32_t periodMs{1000};   // период переключения яркости, мс
    LedColorPriority priority{LedColorPriority::One};
    uint32_t durationMs{0};    // 0 = держать, пока не заменят/отпустят
};

/*
 * StatusLed — ИндикаторСостояния.
 *
 * Назначение: драйвер одного адресного светодиода WS2812.
 *
 * Обязанности:
 *  - init() поднять RMT и задачу мигания;
 *  - apply(LedPattern) — мигать интервалами;
 *  - apply(LedBrightnessPattern) — мигать яркостью;
 *  - по истечении durationMs вернуть последний «дефолтный» образец.
 *
 * Принцип: если образец не передан (apply не вызывался), светодиод погашен.
 */
class StatusLed
{
    StatusLed(const StatusLed &) = delete;
    StatusLed &operator=(const StatusLed &) = delete;

public:
    explicit StatusLed(int gpio = 48, uint32_t maxLeds = 1);
    ~StatusLed();

    // init — создать ленту и задачу мигания. До apply() светодиод погашен.
    LedInitResult init(int core);

    /* Показать образец мигания интервалами. */
    LedResult apply(const LedPattern &pattern);

    /* Показать образец мигания яркостью. */
    LedResult apply(const LedBrightnessPattern &pattern);

    /* Время горения длинного сигнала, мс (0 — брать из pattern.timeMs). */
    void setLongMs(uint32_t ms);

    /* Время горения короткого сигнала, мс (0 — брать из pattern.timeMs). */
    void setShortMs(uint32_t ms);

private:
    bool showColor(uint8_t r, uint8_t g, uint8_t b);
    bool showCurrent();
    bool showBrightness(LedColor color, uint8_t percent);
    void blinkTask();
    static void blinkTaskEntry(void *arg);

    int pin;       // пин данных WS2812 (аппаратный параметр)
    uint32_t leds; // число светодиодов в ленте (аппаратный параметр)

    uint32_t longMs_{0};  // время горения длинного сигнала, мс (0 — из pattern.timeMs)
    uint32_t shortMs_{0}; // время горения короткого сигнала, мс (0 — из pattern.timeMs)
    led_strip_handle_t strip{nullptr};
    bool ready{false};

    // Текущее состояние арбитража. По умолчанию — погашено.
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    LedPattern pattern{};
    LedBrightnessPattern brightPattern{};
    bool brightnessMode{false}; // true — показываем brightPattern, иначе pattern
    LedColorPriority currentPriority{LedColorPriority::One};
    LedPattern lastDefault{};
    TickType_t releaseAt{0}; // тик, когда высокий приоритет отпустить (0 — нет)

    TaskHandle_t task{nullptr};
    bool running{false};
};
