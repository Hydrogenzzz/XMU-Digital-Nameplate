# U8g2 for Adafruit GFX
idf_component_register(
    SRCS "src/U8g2_for_Adafruit_GFX.cpp"
         "src/u8g2_fonts.c"
    INCLUDE_DIRS "src"
    REQUIRES arduino Adafruit_GFX_Library
)
