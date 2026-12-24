# Tesla-P4CAN-Ultra

> **Freedom404** · Developer: **lipanlp**
> 基于 **ESP32-P4 + 3× SN65HVD230（原生三路 TWAI CAN）** 的特斯拉车控、行车仪表与辅助驾驶增强固件。

当前版本：**`v3.48.7-Ultra`**　｜　[更新日志 (CHANGELOG)](CHANGELOG.md) · [中文离线演示](zh-CN/dashboard_demo.zh-CN.html) · [Releases 下载](https://github.com/lipanlp/Tesla-P4CAN-Ultra/releases)

---

## 界面预览

全新重构的中文界面支持**浅色 / 深色自动跟随**，并全面适配**竖屏手机 / 折叠屏展开双栏座舱 / 横屏宽屏**，采用 **首页 · 功能 · 车况 · 设置** 四栏结构与全局模糊搜索：

| 首页（深色模式） | 首页（浅色模式） | 电池健康体检（双环只读） |
| :---: | :---: | :---: |
| <img src="docs/screenshots/home-dark.png" width="240" alt="首页深色模式"> | <img src="docs/screenshots/home-light.png" width="240" alt="首页浅色模式"> | <img src="docs/screenshots/battery-dark.png" width="240" alt="电池健康体检"> |

| 智能联动氛围灯 | 全部功能（分类 + 搜索） | 车况与三路 CAN 诊断 |
| :---: | :---: | :---: |
| <img src="docs/screenshots/ambient-light.png" width="240" alt="智能联动氛围灯"> | <img src="docs/screenshots/features-light.png" width="240" alt="全部功能分类"> | <img src="docs/screenshots/diagnose-light.png" width="240" alt="车况与三路 CAN 诊断"> |

**折叠屏展开 / 横屏双栏座舱视图（≥ 640px 自动展开）：**

<p align="center">
  <img src="docs/screenshots/home-fold-dark.png" width="540" alt="折叠屏展开双栏座舱视图">
</p>

> 本地用浏览器直接打开 [zh-CN/dashboard_demo.zh-CN.html](zh-CN/dashboard_demo.zh-CN.html) 即可离线体验完整交互（演示使用本地模拟数据，不连接真实车辆）。

---

## 核心功能

### 1. 全新中文首页与快捷导航
- **行车仪表与辅助驾驶实时状态卡**：集中显示实时车速、P/R/N/D 挡位、驾驶模式、剩余电量、即时充放电功率（蓝放绿充），以及直读 `0x399 / 0x370 / 0x238` 的 **辅助驾驶实时状态卡**（状态徽标、动态行车提示、当前路段、变道状态与方向盘扭矩），点击直达 **全屏 OLED HUD**、**电池健康体检** 或 **辅助驾驶配置**。
- **首页电池预热控制**：直接查看电池包均温、调节停止温度并一键启停；首页与详情页共用设备反馈，区分「等待车辆信号 / 等待加热反馈 / 加热中」，杜绝重复提交与旧回包覆盖。
- **自定义常用功能（2×4 八快捷入口）**：默认提供 **氛围灯 / 加速计时 / 自动驾驶 / 进阶设置 / 动力模式 / 眨眼雨刮 / 远光频闪 / 离车泊入** 8 项双排快捷入口，支持按车型自定义排序与编辑；顶部全局搜索支持中文名、旧名称与缩写模糊定位。

### 2. 辅助驾驶与行车增强
- **R79 解锁 & Nag 抑制 & 连续 AP**：原生高优抢占槽、方向盘手握提醒抑制、变道后自动重连 AP、NOA 进阶自动转向灯、TLSSC 红绿灯/停车标志控制与恢复。
- **高优先级 `0x331` 防重启强化**：支持 4 种 byte0 覆写策略（NVS 记忆）、P 挡底盘直发双回显、X170 常电休眠防唤醒保护、MCU 重启自动重武装及 64 条原始 `0x331` CSV 日志导出。
- **无限距离召唤（`0x309 → 0x3DB`）**：57-bit 车辆自身 GPS 坐标替换 + 10 Hz 稳定心跳补发，完整保留松手即停安全机制。
- **离车自动泊入（实验性）**：独立会话级安全状态机（开机默认关闭、不写 NVS、与漂移/越野/ESP 互锁），等待制动/车位期间不输出控制帧，中止请求支持忙时重试与状态区分。
- **智能 Kickdown 地板电 & 牵引力控制**：柔和 / 均衡 / 激进三档模式（深度 + `dP/dt` 双条件触发、刹车/AP 瞬退）；支持脱困打滑 Slip Start、越野模式、P 挡 Dyno 漂移与退出显式回正；支持 SmartShift 自动换挡。

### 3. 影音仪表、灯光与无线配件
- **全屏 OLED HUD & 0–100 弹射加速计时器**：5 Hz 横屏防眩光副屏仪表（含 WakeLock）；基于 50 Hz `0x257` 自动测 `0–60 / 0–100 / 60–120 km/h` 与峰值功率，绘制加速曲线并保存历史最佳。
- **智能 CAN 联动蓝牙氛围灯**：直连第三方 **LED BLE / XCP (`7E ... EF`)** 及 **LED DMX (`7B FF / 7B`)** 灯带，支持 1600 万色、7 大主题、NVS 校验持久化与一键释放蓝牙；支持 **9 项细粒度独立联动开关 + 8 项独立自定义配色**（急加速/地板电、强动能回收、AP、NOA、转向灯/双闪、眨眼致谢、R 挡倒车、P 挡迎宾、休眠熄灯），点选联动色可 2.5 秒实时在灯带预览。
- **灯光与雨刮增强**：远光灯多模式爆闪（默认短拉 + 长拉松手即停）、「左右眨眼」礼貌致谢、AP 强制关闭自动雨刮（手动按雨刮让位 20 秒）、动态刹车灯。
- **S3XY 蓝牙按键隔离调度**：按键执行与扫描解耦，适配 ESP32-C5/C6 并发连接上限而不挤掉已连设备。

### 4. 系统稳定性与硬件诊断
- **WebServer 防卡死自愈看门狗 & `ETag` 304 缓存**：跨核无竞态监测死连接并自动 `shutdown` 破僵（完全豁免 `/update` OTA）；静态资源支持 `ETag` 304 秒开；低堆内存 `503` 熔断 + 零堆分配 `GET /api/system/heap`。
- **CAN 局部唤醒有界恢复**：彻底消除驻车/哨兵模式局部唤醒时的无限硬重启循环。
- **芯片热监控 & 12 次重启黑匣子**：读取 ESP32-P4 片内温度传感器（自动宽温换挡），`RTC_NOINIT_ATTR` 记录最近 12 次重启原因、运行时长、温度与堆内存；内置可视化中文 CAN 抓包分析器与 Wi-Fi 空闲休眠降温。

---

## 快速上手与固件刷写

### 1. 直接网页 OTA 升级（推荐）
- **最新正式版（自动变道期扭矩防退 AP + 眨眼节奏与必熄灭修复 + 远光爆闪新增焕新 `0x3C2` 按键通道与 `0x249` 防丢帧修复）**：
  - **ESP32-C5 版**：[firmware/Tesla-P4CAN-Ultra-v3.48.7-zhCN-C5-ota.bin](firmware/Tesla-P4CAN-Ultra-v3.48.7-zhCN-C5-ota.bin)（适用于 **ESP32-P4 REV3.X + ESP32-C5 / 32 MB Flash**）
  - **ESP32-C6 版**：[firmware/Tesla-P4CAN-Ultra-v3.48.7-zhCN-C6-ota.bin](firmware/Tesla-P4CAN-Ultra-v3.48.7-zhCN-C6-ota.bin)（适用于 **ESP32-P4 REV3.X + ESP32-C6 / 32 MB Flash**）
- **历史对照包**：[v3.48.6 C5](firmware/Tesla-P4CAN-Ultra-v3.48.6-zhCN-C5-ota.bin) · [v3.48.6 C6](firmware/Tesla-P4CAN-Ultra-v3.48.6-zhCN-C6-ota.bin)
- **刷写步骤**：
  1. 车辆挂 P 挡，手机连接模块默认热点 `P4-CAN-XXXX`；
  2. 浏览器访问 `http://192.168.4.1`；
  3. 进入 **「设置 → 固件更新」** 上传 `.bin` 文件，等待进度完成自动重启即可。

### 2. 硬件接线与收发器改造

#### 默认 CAN 引脚映射（可在「车况 → CAN GPIO」修改）

| 物理总线 | TWAI 控制器 | TX 引脚 | RX 引脚 |
| :--- | :--- | :---: | :---: |
| **CAN 1 · BODY（车身）** | TWAI 0 | GPIO 20 | GPIO 21 |
| **CAN 2 · CHASSIS（底盘）** | TWAI 1 | GPIO 22 | GPIO 23 |
| **CAN 3 · PARTY（动力）** | TWAI 2 | GPIO 26 | GPIO 27 |

#### SN65HVD230 收发器硬件必改项
1. **拆除 `120 Ω`（丝印 `121`）终端电阻**，保持焊盘开路（万用表测 CANH–CANL 应为几十 kΩ，切勿短接）。
2. **拆除第 8 脚 `Rs` 旁的 `10 kΩ`（丝印 `103` 或 `01C`）斜率电阻并短接焊盘至 GND**，启用 **1 Mbps 高速模式**。

---

## 从源码编译与回归测试

### 1. 编译固件（Arduino-ESP32 `3.3.12`）
```bash
# 1. 重建内嵌中文页面资源（修改 dashboard_source.zh-CN.html 后执行）
python3 tools/build_dashboard.py

# 2. 生成内嵌中文界面的独立构建工程
sketch="$(python3 tools/prepare_chinese_build.py \
  --project . \
  --destination ./build_variants/work \
  --output-root ./build_variants)"

# 3. 使用 arduino-cli 编译（ESP32-P4 REV3.X / 32MB Flash）
arduino-cli compile \
  --fqbn esp32:esp32:esp32p4:ChipVariant=postv3,FlashSize=32M,PartitionScheme=app3M_fat9M_16MB,PSRAM=enabled,USBMode=hwcdc,CDCOnBoot=cdc,FlashMode=qio \
  --output-dir ./build_variants/firmware \
  "$sketch"
```
> **无线协处理器说明**：板载 **ESP32-C5**（如部分 Waveshare ESP32-P4-WIFI6 批次）需先安装对应的 ESP32-C5 hosted SDK；板载 **ESP32-C6** 直接使用官方 Arduino-ESP32 `3.3.12` 编译即可（C5/C6 依赖校验记录于 `tools/hosted_sdk_3.3.12.json`）。英文界面可通过 `python3 tools/build_dashboard.py --language en` 独立构建。

### 2. 运行回归测试
```bash
# 中文首页与交互 Playwright 回归测试（可设 P4_UI_SCREENSHOTS 指定截图目录）
node tests/test_vehicle_overview.js

# 完整主机回归测试（C++17 / Python / Playwright）
python3 tools/run_regression.py --logs /tmp/p4can-regression-logs
```

---

## 开源协议与免责声明

本项目遵循 **GNU General Public License v3.0 (GPL-3.0)** 开源协议，详见 [LICENSE](LICENSE)。

> **安全提示**：本固件及实验性车控功能仅供封闭场地与台架研究测试使用。任何涉及辅助驾驶、召唤与自动泊车的功能均要求驾驶员全程保持专注与人工接管准备，使用即代表自行承担全部风险。
