# 电子名牌-厦门大学电子设计与工艺实训任务

ESP32-S3 驱动的 **4.2 寸三色墨水屏桌面摆件**，集日历、天气、课程表、倒数日、AI 语音助手于一体。

基于 [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) 和 [J-Calendar](https://github.com/Hydrogenzzz/J-Calendar) 构建。

---

## 功能

### 墨水屏显示（三页切换）
| 页 | 内容 |
|----|------|
| 日历 | 月历视图、农历、节气、节假日、和风天气、倒数日、电量 |
| 名牌 | 姓名 + 学校大字位图 |
| 课程表 | 每日课程 + 上课地点 + 备忘 |

### 小智 AI 语音助手
- 按住说话（PTT），松手发送
- MQTT 连接小智服务器，支持对话 / 知识问答 / 设备控制
- 音量可调

### 配网 & 配置
- 首次开机自动开 WiFi 热点，手机配网
- 网页端配置 WiFi、天气 Key、倒数日、课程表等

---

## 硬件

| 组件 | 型号 |
|------|------|
| 主控 | ESP32-S3 (MCN16R8, 16MB Flash + 8MB PSRAM) |
| 屏幕 | GDEY042Z98 4.2" 三色墨水屏 (400×300, SSD1683) |
| 麦克风 | MEMS I2S |
| 功放 | NS4168 D 类 |
| 电池 | 锂电池 (ADC 检测电量) |

### 引脚分配

| 功能 | GPIO |
|------|------|
| SPI SCK | 17 |
| SPI MOSI | 18 |
| SPI CS | 9 |
| SPI DC | 3 |
| SPI RST | 8 |
| SPI BUSY | 10 |
| I2S IN (MIC) | 4 |
| I2S WS | 5 |
| I2S BCK | 6 |
| I2S OUT (Speaker) | 15 |
| KEY_M (BOOT) | 0 |
| PTT 按键 | 47 |
| BUT+ (翻页/音量) | 40 |
| BUT- (翻页/音量) | 39 |
| 灰度传感器 D0 | 42 |
| 电池 ADC | 1 |

---

## 编译 & 烧录

**环境**：ESP-IDF v5.5.4 + Arduino (作为组件)

```powershell
# 1. 导入环境
C:\Espressif\Initialize-Idf.ps1

# 2. 编译
cd XMU-Digital-Nameplate
idf.py set-target esp32s3
idf.py build

# 3. 烧录 + 串口监视
idf.py flash monitor
```

首次编译需下载依赖组件（约 5-10 分钟），后续增量编译很快。

---

## 使用

### 首次配网
1. 烧录后开机，自动开启热点 `ESP32_xxxxxx`
2. 手机连热点，浏览器访问 `192.168.4.1`
3. 填写 WiFi、和风天气 Key、位置 ID、倒数日、课程表
4. 保存后设备自动重启连 WiFi

### 按键

| 按键 | 单击 | 双击 | 长按 |
|------|------|------|------|
| KEY_M | 小智对话切换 | 开配网热点 | 按住说话 |
| BUT+ | 下一页 | 音量 +10 | — |
| BUT- | 上一页 | 音量 -10 | — |
| PTT | — | — | 按住说话 |

### 灰度传感器
遮挡自动刷新墨水屏。
（该部分需要自行增加模块，请自行删除）
---

## 配置参数

| 参数 | 说明 | 示例 |
|------|------|------|
| 和风天气 Key | [dev.qweather.com](https://dev.qweather.com) 免费申请 | `abc123...` |
| 位置 ID | 和风天气城市 ID | 厦门 `350200` |
| CD_DAY_LABLE | 倒数日标签 | `距离考研` |
| CD_DAY_DATE | 倒数日日期 | `20251220` |
| TAG_DAYS | 日历标记日 | `15,22` |
| SI_WEEK_1ST | 每周首日 (0=日) | `0` |
| STUDY_SCHEDULE | 每日课程 | `周一:高数/英语/空/空/空` |
| COURSE_LOCATIONS | 上课地点 | `周一:南强二/联兴楼` |
| DAILY_NOTE | 每日备忘 | `交作业` |

---

## 项目结构

```
├── main/                    # 主程序
│   ├── main.cpp             # 入口, WiFi 连接, 按键, 灰度传感器
│   ├── screen_ink.cpp/h     # 墨水屏驱动 & 绘制
│   ├── application.cc/h     # 小智 AI 状态机
│   ├── boards/              # 板级定义
│   │   └── bread-compact-wifi/
│   │       └── compact_wifi_board.cc  # 按键逻辑 & 硬件初始化
│   ├── audio/               # 音频编解码 (NoAudiocodec)
│   ├── protocols/           # 通信协议 (MQTT)
│   ├── config.h             # 默认配置
│   └── wiring.h             # 引脚定义
├── components/              # 本地组件
│   ├── GxEPD2/              # 墨水屏驱动
│   ├── U8g2_for_Adafruit_GFX/
│   └── WiFiManager/         # WiFi 配网
├── TEST/                    # 独立墨水屏测试程序
└── partitions/v2/           # 分区表
```

---

## 致谢

- [小智 AI](https://github.com/78/xiaozhi-esp32) — AI 语音框架
- [GxEPD2](https://github.com/ZinggJM/GxEPD2) — 墨水屏驱动
- [u8g2](https://github.com/olikraus/u8g2) — 字体渲染
- [WiFiManager](https://github.com/tzapu/WiFiManager) — 配网组件
- [和风天气](https://dev.qweather.com) — 天气 API

---

## License

MIT
