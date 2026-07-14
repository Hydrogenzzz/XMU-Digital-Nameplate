# ====== blink 墨水屏 + xiaozhi AI 合并构建 ======

# ---------- blink 源文件 ----------
set(BLINK_SRCS
    "main.cpp"
    "screen_ink.cpp"
    "weather.cpp"
    "_sntp.cpp"
    "_preference.cpp"
    "battery.cpp"
    "led.cpp"
    "holiday.cpp"
    "nongli.cpp"
    "u8g2_font_qweather_icon_16.c"
)

# ---------- xiaozhi 核心源文件 ----------
set(XIAOZHI_SRCS
    "application.cc"
    "device_state_machine.cc"
    "assets.cc"
    "ota.cc"
    "settings.cc"
    "system_info.cc"
    "mcp_server.cc"
    # audio
    "audio/audio_codec.cc"
    "audio/audio_service.cc"
    "audio/demuxer/ogg_demuxer.cc"
    "audio/codecs/no_audio_codec.cc"
    "audio/codecs/box_audio_codec.cc"
    "audio/codecs/es8311_audio_codec.cc"
    "audio/codecs/es8374_audio_codec.cc"
    "audio/codecs/es8388_audio_codec.cc"
    "audio/codecs/es8389_audio_codec.cc"
    "audio/codecs/dummy_audio_codec.cc"
    "audio/processors/audio_debugger.cc"
    "audio/processors/no_audio_processor.cc"
    # display
    "display/display.cc"
    # led
    "led/single_led.cc"
    "led/circular_strip.cc"
    "led/gpio_led.cc"
    # protocols
    "protocols/protocol.cc"
    "protocols/mqtt_protocol.cc"
    "protocols/websocket_protocol.cc"
)

# ---------- xiaozhi board 公共文件 ----------
set(XIAOZHI_BOARD_COMMON_SRCS
    "boards/common/board.cc"
    "boards/common/wifi_board.cc"
    "boards/common/adc_battery_monitor.cc"
    "boards/common/afsk_demod.cc"
    "boards/common/axp2101.cc"
    "boards/common/backlight.cc"
    "boards/common/button.cc"
    "boards/common/i2c_device.cc"
    "boards/common/power_save_timer.cc"
    "boards/common/press_to_talk_mcp_tool.cc"
    "boards/common/sy6970.cc"
    "boards/common/system_reset.cc"
)

# ---------- Board 选择: bread-compact-wifi ----------
set(BOARD_TYPE "bread-compact-wifi")
set(BUILTIN_TEXT_FONT font_puhui_basic_14_1)
set(BUILTIN_ICON_FONT font_awesome_14_1)
list(APPEND XIAOZHI_BOARD_COMMON_SRCS
    "boards/${BOARD_TYPE}/compact_wifi_board.cc"
)

# ---------- 音频处理器 ----------
list(APPEND XIAOZHI_SRCS "audio/processors/afe_audio_processor.cc")
list(APPEND XIAOZHI_SRCS "audio/wake_words/afe_wake_word.cc")
list(APPEND XIAOZHI_SRCS "audio/wake_words/custom_wake_word.cc")

# ---------- 合并所有源 ----------
set(ALL_SRCS ${BLINK_SRCS} ${XIAOZHI_SRCS} ${XIAOZHI_BOARD_COMMON_SRCS})

# Xiaozhi audio assets (zh-CN + common sounds)
file(GLOB LANG_SOUNDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/locales/zh-CN/*.ogg)
file(GLOB COMMON_SOUNDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/common/*.ogg)

idf_component_register(
    SRCS ${ALL_SRCS}
    EMBED_FILES ${LANG_SOUNDS} ${COMMON_SOUNDS}
    WHOLE_ARCHIVE
    INCLUDE_DIRS
        "."
        "display"
        "audio"
        "audio/demuxer"
        "protocols"
        "boards/common"
        "boards/${BOARD_TYPE}"
    REQUIRES
        arduino
        GxEPD2
        ArduinoUZlib
        WiFiManager
        OneButton
        U8g2_for_Adafruit_GFX
        Adafruit_GFX_Library
        Adafruit_BusIO
    PRIV_REQUIRES
        esp_pm
        esp_psram
        esp_netif
        esp_driver_gpio
        esp_driver_uart
        esp_driver_spi
        esp_driver_i2c
        esp_driver_i2s
        esp_app_format
        app_update
        spi_flash
        console
        efuse
        fatfs
)

target_compile_options(${COMPONENT_TARGET} PRIVATE
    -finput-charset=UTF-8 -fexec-charset=UTF-8
)

# Board 编译宏
target_compile_definitions(${COMPONENT_LIB}
    PRIVATE BOARD_TYPE=\"${BOARD_TYPE}\" BOARD_NAME=\"${BOARD_TYPE}\"
    PRIVATE BUILTIN_TEXT_FONT=${BUILTIN_TEXT_FONT} BUILTIN_ICON_FONT=${BUILTIN_ICON_FONT}
)

# Fix Windows case-insensitive filename collision:
# Arduino has NetworkInterface.h, ML307 has network_interface.h
# Both resolve to the same file on Windows. Prepend ML307 include dir.
target_include_directories(${COMPONENT_LIB} BEFORE PRIVATE
    "${CMAKE_SOURCE_DIR}/managed_components/78__esp-ml307/include"
)
