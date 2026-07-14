#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>
#include "esp_sleep.h"
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>

#include <wiring.h>
#include "battery.h"
#include "led.h"
#include "_sntp.h"
#include "weather.h"
#include "screen_ink.h"

#define GRAY_SENSOR_PIN 42
#include "_preference.h"
#include "version.h"

// ====== xiaozhi AI ======
#include "application.h"
#define XIAOZHI_TAG "xiaozhi"

// ====== WiFiManager 参数 ======
WiFiManager wm;
WiFiManagerParameter para_qweather_host("qweather_host", "和风天气Host", "", 64);
WiFiManagerParameter para_qweather_key("qweather_key", "和风天气API Key", "", 32);
WiFiManagerParameter para_qweather_type("qweather_type", "天气类型（0:每日天气，1:实时天气）", "0", 2, "pattern='\\[0-1]{1}'");
WiFiManagerParameter para_qweather_location("qweather_loc", "位置ID", "", 64);
WiFiManagerParameter para_cd_day_label("cd_day_label", "倒数日（4字以内）", "", 10);
WiFiManagerParameter para_cd_day_date("cd_day_date", "日期（yyyyMMdd）", "", 8, "pattern='\\d{8}'");
WiFiManagerParameter para_tag_days("tag_days", "日期Tag（yyyyMMddx，详见README）", "", 30);
WiFiManagerParameter para_si_week_1st("si_week_1st", "每周起始（0:周日，1:周一）", "0", 2, "pattern='\\[0-1]{1}'");
WiFiManagerParameter para_study_schedule("study_schedule", "课程表", "0", 4000);
WiFiManagerParameter para_daily_note("daily_note", "日程", "0", 2000);

// ====== 状态变量 ======
bool _wifi_flag = false;
unsigned long _wifi_failed_millis;
unsigned long _idle_millis;
unsigned long TIME_TO_SLEEP = 180 * 1000; // 3分钟无操作后休眠
TaskHandle_t xiaozhi_task_handle = nullptr;

// ====== 外部引用 ======
extern String _study_schedule;

// ====== 函数声明 ======
void print_wakeup_reason();
void go_sleep();

// ====== xiaozhi 后台任务 ======
void xiaozhi_task(void *param)
{
    auto &app = Application::GetInstance();
    ESP_LOGI(XIAOZHI_TAG, "Xiaozhi task starting...");
    app.Run(); // 阻塞，永不返回
}

// ====== 墨水屏回调（供 xiaozhi board 调用） ======
void ink_refresh_and_toggle()
{
    if (wm.getConfigPortalActive())
        return;
    Serial.println("[Ink] Refresh screen.");
    si_screen();
    _idle_millis = millis();
}

static void load_params_from_nvs()
{
    Preferences pref;
    pref.begin(PREF_NAMESPACE);
    para_qweather_host.setValue(pref.getString(PREF_QWEATHER_HOST, "").c_str(), 64);
    para_qweather_key.setValue(pref.getString(PREF_QWEATHER_KEY, "").c_str(), 32);
    para_qweather_type.setValue(pref.getString(PREF_QWEATHER_TYPE, "0").c_str(), 2);
    para_qweather_location.setValue(pref.getString(PREF_QWEATHER_LOC, "").c_str(), 64);
    para_cd_day_label.setValue(pref.getString(PREF_CD_DAY_LABLE, "").c_str(), 10);
    para_cd_day_date.setValue(pref.getString(PREF_CD_DAY_DATE, "").c_str(), 8);
    para_tag_days.setValue(pref.getString(PREF_TAG_DAYS, "").c_str(), 30);
    para_si_week_1st.setValue(pref.getString(PREF_SI_WEEK_1ST, "0").c_str(), 2);
    para_study_schedule.setValue(pref.getString(PREF_STUDY_SCHEDULE, "0").c_str(), 4000);
    para_daily_note.setValue(pref.getString(PREF_DAILY_NOTE, "0").c_str(), 2000);
    pref.end();
}

static void add_wifimanager_params()
{
    wm.addParameter(&para_qweather_host);
    wm.addParameter(&para_qweather_key);
    wm.addParameter(&para_qweather_type);
    wm.addParameter(&para_qweather_location);
    wm.addParameter(&para_cd_day_label);
    wm.addParameter(&para_cd_day_date);
    wm.addParameter(&para_tag_days);
    wm.addParameter(&para_si_week_1st);
    wm.addParameter(&para_study_schedule);
    wm.addParameter(&para_daily_note);
}

void ink_config_portal()
{
    if (wm.getConfigPortalActive())
        return;
    Serial.println("[Ink] Opening config portal.");
    if (weather_status() == 0)
        weather_stop();

    // 参数已在 setup() 中注册，直接开启非阻塞配置门户
    wm.startConfigPortal("J-Calendar", "");
    _idle_millis = millis();
}

void ink_flip_next()
{
    if (wm.getConfigPortalActive())
        return;
    Serial.println("[Ink] Next page.");
    Preferences pref;
    pref.begin(PREF_NAMESPACE);
    int si_type = pref.getInt(PREF_SI_TYPE);
    bool hasSchedule = !_study_schedule.isEmpty();
    int pages[] = {0, 1, 2};
    int pageCount = hasSchedule ? 3 : 2;
    int idx = 0;
    for (int i = 0; i < pageCount; i++)
    {
        if (pages[i] == si_type)
        {
            idx = i;
            break;
        }
    }
    idx = (idx + 1) % pageCount;
    pref.putInt(PREF_SI_TYPE, pages[idx]);
    pref.end();
    si_screen();
    _idle_millis = millis();
}

void ink_flip_prev()
{
    if (wm.getConfigPortalActive())
        return;
    Serial.println("[Ink] Prev page.");
    Preferences pref;
    pref.begin(PREF_NAMESPACE);
    int si_type = pref.getInt(PREF_SI_TYPE);
    bool hasSchedule = !_study_schedule.isEmpty();
    int pages[] = {0, 1, 2};
    int pageCount = hasSchedule ? 3 : 2;
    int idx = 0;
    for (int i = 0; i < pageCount; i++)
    {
        if (pages[i] == si_type)
        {
            idx = i;
            break;
        }
    }
    idx = (idx - 1 + pageCount) % pageCount;
    pref.putInt(PREF_SI_TYPE, pages[idx]);
    pref.end();
    si_screen();
    _idle_millis = millis();
}

// ====== 唤醒原因 ======
void print_wakeup_reason()
{
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    switch (wakeup_reason)
    {
    case ESP_SLEEP_WAKEUP_EXT0:
        Serial.println("Wake: GPIO0");
        break;
    case ESP_SLEEP_WAKEUP_EXT1:
    {
        Serial.println("Wake: RTC_CNTL");
        uint64_t status = esp_sleep_get_ext1_wakeup_status();
        Serial.printf("  mask=0x%016llX\r\n", status);
        break;
    }
    case ESP_SLEEP_WAKEUP_TIMER:
        Serial.println("Wake: timer");
        break;
    default:
        Serial.println("Wake: power-on / reset");
    }
}

// ====== 休眠 ======
void go_sleep()
{
    ESP_LOGI(XIAOZHI_TAG, "Going to deep sleep...");

    // 如果有xiaozi任务在运行，先暂停
    if (xiaozhi_task_handle)
    {
        vTaskSuspend(xiaozhi_task_handle);
    }

    delay(100); // 等串口输出完成

    uint64_t p;
    Preferences pref;
    pref.begin(PREF_NAMESPACE);
    String _qweather_key = pref.getString(PREF_QWEATHER_KEY, "");
    pref.end();

    time_t now;
    time(&now);
    struct tm local;
    localtime_r(&now, &local);
    if (_qweather_key.length() == 0 || weather_type() == 0)
    {
        int secondsToNextDay = (24 - local.tm_hour) * 3600 - local.tm_min * 60 - local.tm_sec;
        Serial.printf("Sleep to next day: %d s.\n", secondsToNextDay);
        p = (secondsToNextDay < 0) ? (uint64_t)(3600 * 24) : (uint64_t)(secondsToNextDay + 30);
    }
    else
    {
        int secondsToNextHour = (60 - local.tm_min) * 60 - local.tm_sec;
        if ((local.tm_hour % 2) == 0)
            secondsToNextHour += 3600;
        Serial.printf("Sleep to next even hour: %d s.\n", secondsToNextHour);
        p = (secondsToNextHour < 0) ? (uint64_t)3600 : (uint64_t)(secondsToNextHour + 10);
    }

    esp_sleep_enable_timer_wakeup(p * 1000000ULL);
    esp_sleep_enable_ext0_wakeup(KEY_M, LOW);

    esp_sleep_pd_config(ESP_PD_DOMAIN_XTAL, ESP_PD_OPTION_OFF);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC8M, ESP_PD_OPTION_OFF);
    gpio_deep_sleep_hold_dis();

    // 省电: 重置墨水屏引脚
    gpio_reset_pin(SPI_CS);
    gpio_reset_pin(SPI_DC);
    gpio_reset_pin(SPI_RST);
    gpio_reset_pin(SPI_BUSY);
    gpio_reset_pin(SPI_MOSI);
    gpio_reset_pin(SPI_MISO);
    gpio_reset_pin(SPI_SCK);

    esp_deep_sleep_start();
}

// ====== setup ======
void setup()
{
    delay(500);
    Serial.begin(115200);
    Serial.println("\n\n--- Boot ---");
    print_wakeup_reason();

    Serial.println("=======================");
    Serial.printf("  J-Calendar  v%s\n", J_VERSION);
    Serial.println("  + xiaozhi AI  2.2.4");
    Serial.println("=======================\n");

    led_init();
    led_on();
    delay(100);
    pinMode(GRAY_SENSOR_PIN, INPUT_PULLUP); // 灰度传感器 D0
    int voltage = readBatteryVoltage();
    Serial.printf("[Batt] %d mV\n", voltage);
    if (voltage < 2500)
    {
        Serial.println("[WARN] No battery or ADC.");
    }
    else if (voltage < 3000)
    {
        Serial.println("[WARN] Battery < 3.0V, deep sleep.");
        go_sleep();
    }
    else if (voltage < 3300)
    {
        Serial.println("[WARN] Battery < 3.3V, low power warning.");
        si_warning("电量不足，请充电！");
        go_sleep();
    }
    else if (voltage > 4400)
    {
        Serial.println("[INFO] No battery (USB powered).");
    }

    // ====== WiFi 连接 ======
    Serial.println("[WiFi] Connecting...");
    led_fast();
    wm.setHostname("J-Calendar");
    wm.setEnableConfigPortal(false); // autoConnect 失败不自动启动 portal
    wm.setConnectTimeout(10);
    wm.setConfigPortalBlocking(false); // 配置门户非阻塞，在 loop() 中 process()

    // 加载已有参数并注册到 WiFiManager，首次配网时也能填天气/倒数日等
    load_params_from_nvs();
    add_wifimanager_params();

    // 保存自定义参数（天气/倒数日等），不重启——WiFiManager 还会继续尝试连 WiFi
    wm.setSaveParamsCallback([]()
                             {
        Preferences pref;
        pref.begin(PREF_NAMESPACE);
        pref.putString(PREF_QWEATHER_HOST, para_qweather_host.getValue());
        pref.putString(PREF_QWEATHER_KEY, para_qweather_key.getValue());
        pref.putString(PREF_QWEATHER_TYPE, strcmp(para_qweather_type.getValue(), "1") == 0 ? "1" : "0");
        pref.putString(PREF_QWEATHER_LOC, para_qweather_location.getValue());
        pref.putString(PREF_CD_DAY_LABLE, para_cd_day_label.getValue());
        pref.putString(PREF_CD_DAY_DATE, para_cd_day_date.getValue());
        pref.putString(PREF_TAG_DAYS, para_tag_days.getValue());
        pref.putString(PREF_SI_WEEK_1ST, strcmp(para_si_week_1st.getValue(), "1") == 0 ? "1" : "0");
        pref.putString(PREF_STUDY_SCHEDULE, para_study_schedule.getValue());
        pref.putString(PREF_DAILY_NOTE, para_daily_note.getValue());
        pref.end();
        Serial.println("[WiFi] Custom params saved."); });

    // WiFi 连上并保存成功后重启
    wm.setSaveConfigCallback([]()
                             {
        Serial.println("[WiFi] WiFi connected & saved, restarting.");
        ESP.restart(); });

    if (wm.autoConnect())
    {
        Serial.println("[WiFi] Connected OK.");
        led_on();
        _wifi_flag = true;
        // 关闭 WiFi power save，减少管理帧 m f null 刷屏
        esp_wifi_set_ps(WIFI_PS_NONE);
    }
    else
    {
        Serial.println("[WiFi] Connect failed, starting config portal.");
        _wifi_flag = false;
        _wifi_failed_millis = millis();
        wm.startConfigPortal("J-Calendar", ""); // 非阻塞配网热点
    }

    // ====== 初始化 xiaozhi AI ======
    // 仅 GPIO 0 唤醒或首次上电时启动小智，定时器唤醒（仅刷新屏幕）不启动
    esp_sleep_wakeup_cause_t wake_reason = esp_sleep_get_wakeup_cause();
    if (_wifi_flag && (wake_reason == ESP_SLEEP_WAKEUP_EXT0 || wake_reason == ESP_SLEEP_WAKEUP_UNDEFINED))
    {
        ESP_LOGI(XIAOZHI_TAG, "Initializing xiaozhi...");
        auto &app = Application::GetInstance();
        app.Initialize();

        // 在独立任务中运行 xiaozhi (Application::Run 会阻塞)
        xTaskCreatePinnedToCore(
            xiaozhi_task,
            "xiaozhi",
            8192 * 2,
            nullptr,
            1,
            &xiaozhi_task_handle,
            1 // 在 Core 1 上运行，Core 0 留给 Arduino loop
        );
        ESP_LOGI(XIAOZHI_TAG, "Xiaozhi task created.");
    }

    _idle_millis = millis();
    Serial.println("[Setup] Done.");
}

// ====== loop ======
void loop()
{
    // WiFiManager 处理（配置页面需要）
    wm.process();

    // 灰度传感器：检测到遮挡（下降沿）时刷新墨水屏
     static bool last_gray_state = HIGH;
     bool gray_state = digitalRead(GRAY_SENSOR_PIN);
     if (last_gray_state == HIGH && gray_state == LOW)
     {
         Serial.println("[Gray] Obstruction detected (0=BLACK), refreshing screen.");
         if (_sntp_status() > 0 && weather_status() > 0)
         {
             si_screen();
         }
         else
         {
             Serial.println("[Gray] Data not ready, skip refresh.");
         }
     }
     last_gray_state = gray_state;

    // SNTP 同步
    if (_sntp_status() == -1)
    {
        _sntp_exec();
    }
    if (_sntp_status() == SYNC_STATUS_TOO_LATE)
    {
        go_sleep();
    }

    // 获取天气
    if (weather_status() == -1)
    {
        weather_exec();
    }

    // 刷新墨水屏
    if (_sntp_status() > 0 && weather_status() > 0 && si_screen_status() == -1)
    {
        // 不再关 WiFi（xiaozhi 需要一直连着）
        Serial.println("[Ink] Data ready, refreshing screen.");
        si_screen();
    }

    // 空闲超时 → 休眠
    if (!wm.getConfigPortalActive() && (millis() - _idle_millis > TIME_TO_SLEEP))
    {
        if (_wifi_flag || (!_wifi_flag && millis() - _wifi_failed_millis > 300000))
        {
            go_sleep();
        }
    }
    if (wm.getConfigPortalActive() && millis() - _idle_millis > TIME_TO_SLEEP)
    {
        go_sleep();
    }

    // 如果 WiFi 一直连不上（5分钟），直接休眠
    if (!_wifi_flag && millis() - _wifi_failed_millis > 300000)
    {
        go_sleep();
    }

    delay(50);
}
