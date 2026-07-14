# GxEPD2 Library as ESP-IDF component
file(GLOB_RECURSE GxEPD2_SRCS ${CMAKE_CURRENT_LIST_DIR}/src/*.cpp)

idf_component_register(
    SRCS ${GxEPD2_SRCS}
    INCLUDE_DIRS "src"
    REQUIRES arduino Adafruit_GFX_Library Adafruit_BusIO
)
