#include "codecs/no_audio_codec.h"
#include "wifi_board.h"
// #include "display/oled_display.h"     // 墨水屏由外部处理
#include "display/display.h" // NoDisplay
#include "application.h"
#include "assets/lang_config.h"
#include "button.h"
#include "config.h"
// #include "lamp_controller.h"          // LAMP removed — GPIO 18 used by SPI_MOSI
#include "led/single_led.h"
#include "mcp_server.h"
#include "system_reset.h"

#include <esp_log.h>

#define TAG "CompactWifiBoard"

// 墨水屏回调（由 main.cpp 提供）
extern void ink_refresh_and_toggle();
extern void ink_config_portal();
extern void ink_flip_next();
extern void ink_flip_prev();

class CompactWifiBoard : public WifiBoard
{
private:
    // i2c_master_bus_handle_t display_i2c_bus_;  // 墨水屏由外部处理，去除 I2C 显示
    // esp_lcd_panel_io_handle_t panel_io_ = nullptr;
    // esp_lcd_panel_handle_t panel_ = nullptr;
    // Display* display_ = nullptr;
    Button boot_button_;
    Button touch_button_;
    Button volume_up_button_;
    Button volume_down_button_;

    // ==================== 显示相关已注释（墨水屏由外部工作区处理） ====================
    // void InitializeDisplayI2c() {
    //     i2c_master_bus_config_t bus_config = {
    //         .i2c_port = (i2c_port_t)0,
    //         .sda_io_num = DISPLAY_SDA_PIN,
    //         .scl_io_num = DISPLAY_SCL_PIN,
    //         .clk_source = I2C_CLK_SRC_DEFAULT,
    //         .glitch_ignore_cnt = 7,
    //         .intr_priority = 0,
    //         .trans_queue_depth = 0,
    //         .flags = {
    //             .enable_internal_pullup = 1,
    //         },
    //     };
    //     ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &display_i2c_bus_));
    // }
    //
    // void InitializeSsd1306Display() {
    //     ... (snip)
    // }

    void InitializeButtons()
    {
        // GPIO 0: 单击=切换对话, 双击=配网, 按下/松开=按住说话(PTT)
        boot_button_.OnClick([this]()
                             {
            ESP_LOGI(TAG, "BOOT button click (toggle chat)");
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState(); });
        boot_button_.OnDoubleClick([this]()
                                   {
            ESP_LOGI(TAG, "BOOT button double-click -> config portal");
            ink_config_portal(); });
        boot_button_.OnPressDown([this]()
                                 {
            ESP_LOGI(TAG, "BOOT button press down");
            Application::GetInstance().StartListening(); });
        boot_button_.OnPressUp([this]()
                               {
            ESP_LOGI(TAG, "BOOT button press up");
            Application::GetInstance().StopListening(); });

        // GPIO 47: 按住说话 (PTT)
        touch_button_.OnPressDown([this]()
                                  { ESP_LOGI(TAG, "TOUCH press down"); Application::GetInstance().StartListening(); });
        touch_button_.OnPressUp([this]()
                                { ESP_LOGI(TAG, "TOUCH press up"); Application::GetInstance().StopListening(); });

        // GPIO 40: 单击=下一页, 双击=音量+
        volume_up_button_.OnClick([this]()
                                  { ESP_LOGI(TAG, "BUT+ click (next page)"); ink_flip_next(); });
        volume_up_button_.OnDoubleClick([this]()
                                        {
            ESP_LOGI(TAG, "BUT+ double-click (volume up)");
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() + 10;
            if (volume > 100) volume = 100;
            codec->SetOutputVolume(volume);
            ESP_LOGI(TAG, "Vol+: %d", volume); });

        // GPIO 39: 单击=上一页, 双击=音量-
        volume_down_button_.OnClick([this]()
                                    { ESP_LOGI(TAG, "BUT- click (prev page)"); ink_flip_prev(); });
        volume_down_button_.OnDoubleClick([this]()
                                          {
            ESP_LOGI(TAG, "BUT- double-click (volume down)");
            auto codec = GetAudioCodec();
            auto volume = codec->output_volume() - 10;
            if (volume < 0) volume = 0;
            codec->SetOutputVolume(volume);
            ESP_LOGI(TAG, "Vol-: %d", volume); });
    }

public:
    CompactWifiBoard()
        : boot_button_(BOOT_BUTTON_GPIO),
          touch_button_(TOUCH_BUTTON_GPIO),
          volume_up_button_(VOLUME_UP_BUTTON_GPIO),
          volume_down_button_(VOLUME_DOWN_BUTTON_GPIO)
    {
        // InitializeDisplayI2c();    // 墨水屏由外部处理
        // InitializeSsd1306Display();
        InitializeButtons();
    }

    virtual Led *GetLed() override
    {
        static SingleLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    virtual AudioCodec *GetAudioCodec() override
    {
#ifdef AUDIO_I2S_METHOD_SIMPLEX
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                               AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK,
                                               AUDIO_I2S_SPK_GPIO_DOUT, AUDIO_I2S_MIC_GPIO_SCK,
                                               AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
#else
        static NoAudioCodecDuplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                              AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS,
                                              AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN);
#endif
        return &audio_codec;
    }

    virtual Display *GetDisplay() override
    {
        static NoDisplay display;
        return &display;
    }
};

DECLARE_BOARD(CompactWifiBoard);
