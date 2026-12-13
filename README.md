# LED — WS2812 status indicator

**English** | [Русский](README.ru.md)

Part of the [MIDCA](https://midca.by/en/) project — open components of the MIDCA control system.

A standalone ESP-IDF (ESP32-S3) project with a reusable `led` component: a
WS2812 status LED with interval patterns (long/short blinks), a brightness
blink mode and a priority arbiter.

## Features

- `led::init(gpio, core)` — bring up the LED on a GPIO, blink task on the given core (0/1).
- `led::apply(LedPattern)` — long/short blinks with time, priority and duration.
- `led::apply(LedBrightnessPattern)` — blink by brightness (e.g. 10% / 30%),
  one colour, no off pauses.
- `led::setLongMs()` / `led::setShortMs()` — blink on-times.
- `led::off()`.
- Priority: a lower-priority pattern does not override a higher one; a pattern
  is released automatically after `durationMs`.

## Layout

```
LED/
├── CMakeLists.txt                  project (ESP-IDF)
├── components/led/
│   ├── include/
│   │   ├── led.h                   C++ facade (namespace led)
│   │   ├── led_result.h            LedInitResult
│   │   └── status_led.h            StatusLed + pattern structs
│   ├── src/
│   ├── CMakeLists.txt
│   └── idf_component.yml           espressif/led_strip
├── main/                           demo: cycles patterns
└── sdkconfig.defaults
```

## API

```cpp
namespace led
{
    LedInitResult init(int gpio, int core);           // gpio: data pin; core: 0/1
    LedResult apply(const LedPattern &pattern);       // interval patterns
    LedResult apply(const LedBrightnessPattern &pattern); // brightness blink
    void setLongMs(uint32_t ms);
    void setShortMs(uint32_t ms);
    void off();
}
```

## Patterns

```cpp
struct LedPattern          // long/short blinks
{
    LedColor color;
    uint8_t  brightness;     // 0..100 %
    uint8_t  longBlinks;
    uint8_t  shortBlinks;
    uint32_t timeMs;         // on-time: long = timeMs, short = timeMs / 3
    LedColorPriority priority;
    uint32_t durationMs;     // 0 = keep until replaced
};

struct LedBrightnessPattern // blink only by brightness
{
    LedColor color;
    uint8_t  brightnessLow;  // 0..100 %
    uint8_t  brightnessHigh; // 0..100 %
    uint32_t periodMs;
    LedColorPriority priority;
    uint32_t durationMs;
};
```

## Dependencies

- `espressif/led_strip` (managed component, `idf_component.yml`).

## Build

```powershell
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## License

MIT — see [LICENSE](LICENSE).
