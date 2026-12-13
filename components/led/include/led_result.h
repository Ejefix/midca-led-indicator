#pragma once
#include <cstdint>

/*
 * LedInitResult — результат инициализации индикатора.
 *
 * Только ошибки, которые касаются LED (RMT и задача мигания), без чужих
 * подсистем (I2S, AFE, Wi-Fi и т.п.). Ok == 0.
 */
enum class LedInitResult : uint8_t
{
    Ok = 0,
    PinConfigFailed,    // не удалось настроить пин
    RmtCreateFailed,    // не удалось создать RMT-ленту
    LedTaskCreateFailed, // не удалось создать задачу мигания
    CoreError
};
