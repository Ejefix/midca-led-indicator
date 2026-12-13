# LED — индикатор на WS2812

[English](README.md) | **Русский**

Часть проекта [MIDCA](https://midca.by/) — открытые компоненты системы управления MIDCA.

## Возможности

- `ledAPI::init(gpio, core)` — поднять индикатор на пине, задача мигания на указанном ядре (0/1).
- `ledAPI::apply(LedPattern)` — длинные/короткие моргания с временем, приоритетом
  и временем удержания.
- `ledAPI::apply(LedBrightnessPattern)` — мигание яркостью (например 10% / 30%),
  один цвет, без пауз и без выключения в 0.
- `ledAPI::setLongMs()` / `ledAPI::setShortMs()` — время горения длинного/короткого.
- `ledAPI::off()`.
- Приоритет: низкий не перебивает высокий; по `durationMs` образец отпускается сам.

## Состав

```
LED/
├── CMakeLists.txt                  проект (ESP-IDF)
├── components/led/
│   ├── include/
│   │   ├── led.h                   C++-фасад (namespace ledAPI)
│   │   ├── led_result.h            LedInitResult
│   │   └── status_led.h            StatusLed + структуры образцов
│   ├── src/
│   ├── CMakeLists.txt
│   └── idf_component.yml           espressif/led_strip
├── main/                           демо: перебирает образцы
└── sdkconfig.defaults
```

## API

```cpp
namespace ledAPI
{
    LedInitResult init(int gpio, int core);           // gpio: пин данных; core: 0/1
    LedResult apply(const LedPattern &pattern);       // интервалы
    LedResult apply(const LedBrightnessPattern &pattern); // мигание яркостью
    void setLongMs(uint32_t ms);
    void setShortMs(uint32_t ms);
    void off();
}
```

## Образцы

```cpp
struct LedPattern          // длинные/короткие моргания
{
    LedColor color;
    uint8_t  brightness;     // 0..100 %
    uint8_t  longBlinks;
    uint8_t  shortBlinks;
    uint32_t timeMs;         // горение: длинное = timeMs, короткое = timeMs / 3
    LedColorPriority priority;
    uint32_t durationMs;     // 0 = держать, пока не заменят
};

struct LedBrightnessPattern // только мигание яркостью
{
    LedColor color;
    uint8_t  brightnessLow;  // 0..100 %
    uint8_t  brightnessHigh; // 0..100 %
    uint32_t periodMs;
    LedColorPriority priority;
    uint32_t durationMs;
};
```

## Зависимости

- `espressif/led_strip` (managed-компонент, `idf_component.yml`).

## Сборка

```powershell
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## Лицензия

MIT — см. [LICENSE](LICENSE).
