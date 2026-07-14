
#ifndef __WIRING_H__
#define __WIRING_H__

#define LOLIN32_LITE


#ifdef LOLIN32_LITE
// Output PIN
#define SPI_MOSI GPIO_NUM_18
#define SPI_MISO GPIO_NUM_19 // Reserved
#define SPI_SCK GPIO_NUM_17
#define SPI_CS GPIO_NUM_9
#define SPI_DC GPIO_NUM_3
#define SPI_RST GPIO_NUM_8
#define SPI_BUSY GPIO_NUM_10
// I2C
#define I2C_SDA GPIO_NUM_35
#define I2C_SCL GPIO_NUM_36
// Other PIN
#define KEY_M GPIO_NUM_0 // 注意：由于此按键负责唤醒，因此需要选择支持RTC唤醒的PIN脚。
#define KEY_NEXT GPIO_NUM_40 // 翻页-下一页 (BUT+)
#define KEY_PREV GPIO_NUM_39 // 翻页-上一页 (BUT-)
#define PIN_LED_R GPIO_NUM_13

#define PIN_ADC GPIO_NUM_1 // ADC
#define PIN_ADC_CTRL GPIO_NUM_2 // ADC
#endif



#define SPI_MOSI GPIO_NUM_18
#define SPI_MISO GPIO_NUM_19 // Reserved
#define SPI_SCK GPIO_NUM_17
#define SPI_CS GPIO_NUM_9
#define SPI_DC GPIO_NUM_3
#define SPI_RST GPIO_NUM_8
#define SPI_BUSY GPIO_NUM_10
// I2C
#define I2C_SDA GPIO_NUM_35
#define I2C_SCL GPIO_NUM_36
// Other PIN
#define KEY_M GPIO_NUM_0 // 注意：由于此按键负责唤醒，因此需要选择支持RTC唤醒的PIN脚。
#define KEY_NEXT GPIO_NUM_40 // 翻页-下一页 (BUT+)
#define KEY_PREV GPIO_NUM_39 // 翻页-上一页 (BUT-)
#define PIN_LED_R GPIO_NUM_13

#define PIN_ADC GPIO_NUM_1 // ADC
#define PIN_ADC_CTRL GPIO_NUM_2 // ADC
#endif
