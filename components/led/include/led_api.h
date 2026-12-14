#pragma once
#include <cstdint>

#include "status_led.h"
#include "led_result.h"

/*
 * led — публичный C++-фасад компонента индикации (WS2812).
 *
 * Внутри — драйвер StatusLed (RMT + задача мигания). Потребителю не нужно
 * знать про RMT и приоритеты: он инициализирует индикатор на нужном GPIO
 * и отдаёт образцы LedPattern через apply().
 *
 * Предусловие: перед любым вызовом (кроме init) должен быть выполнен
 * ledAPI::init(). Нарушение — ошибка программиста, прошивка аварийно
 * останавливается с сообщением в логе, а не молча возвращает ошибку.
 */
namespace ledAPI
{

/* Поднять индикатор на пине gpio (по умолчанию — 48). */
/* gpio — data pin; core — 0 or 1, must be given explicitly. */
LedInitResult init(int gpio, int core);

/* Показать образец: длинные/короткие моргания, время, приоритет. */
LedResult apply(const LedPattern &pattern);

/* Показать образец: мигание яркостью (без пауз и без выключения в 0). */
LedResult apply(const LedBrightnessPattern &pattern);

/* Время горения длинного сигнала, мс (0 — значение по умолчанию 1000). */
void setLongMs(uint32_t ms);

/* Время горения короткого сигнала, мс (0 — значение по умолчанию 300). */
void setShortMs(uint32_t ms);

/* Погасить светодиод. */
LedResult off();
} // namespace ledAPI
