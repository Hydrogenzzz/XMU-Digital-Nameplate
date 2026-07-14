# Adafruit GFX Library
idf_component_register(
    SRCS "Adafruit_GFX.cpp"
         "Adafruit_GrayOLED.cpp"
         "Adafruit_SPITFT.cpp"
         "glcdfont.c"
    INCLUDE_DIRS "."
                  "Fonts"
    REQUIRES arduino Adafruit_BusIO
)
