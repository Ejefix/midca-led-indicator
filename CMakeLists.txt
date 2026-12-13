cmake_minimum_required(VERSION 3.16)

# Отдельный проект LED: прямая прошивка через свой main/.
# Библиотека — components/led/ (её же подключают другие прошивки).
# Внутри: StatusLed (WS2812 через led_strip) + таблица статусов.

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(LED)
