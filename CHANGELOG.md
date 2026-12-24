# Changelog / 更新日志 — Tesla-P4CAN-Ultra

> **Freedom404** · Developer / 开发者: **lipanlp**
> Repository / 仓库: `https://github.com/lipanlp/Tesla-P4CAN-Ultra`

---

## `v3.48.7-Ultra` — 2026-12-24

### 中文
- **扭矩免打扰自动变道期防退出 AP（#10）**（`runtime_gate_pure.h` / `p4can_core_state.h` / `vehicle_logic.h` / `can_runtime.h` / `can_core.h` / `tests/ultra/runtime.cpp`）：
  - 新增自动变道感知门控（`nagAlcInProgressPure()` / `nagLaneChangeBlocksPure()`）：监测到 `0x399` 自动变道执行中（`ALC = 9 / 10`）及变道完成后 **`1500 ms` 居中回正保护窗**期间，自动暂停 A / B / C / H 全模式 `0x370` 扭矩注入（Mode H 同步重置进行中的高扭矩事件），避免与方向盘主动转向对抗触碰反向抢舵阈值而退出 AP；
  - 诊断面板 `Last Skip` 同步支持 `LANE_CHANGE` 标记，AP 退出或 CAN 恢复时自动清零状态。
- **左右眨眼致谢节奏补偿、防吞尾拍与必熄灭修复（#8）**（`ultra_wink_wiper.h` / `tests/ultra/runtime.cpp`）：
  - 修复 Model YL 等车型上因 `0x3F5` 暗半周期或刷新慢导致最后一次取消帧被跳过、转向灯结束后不自动熄灭的问题：改为只要未手动切双闪或切反方向灯就必然补发结束取消帧；
  - 新增第 1→2 拍冷启动节拍补偿（`-120 ms`，下限 `400 ms`）与最后一拍保持余量（`+150 ms`），并将瞬态通道忙由直接中止改为 `30 ms` 自动重试（最多 15 次），解决前两次间隔偏长与最后一下被吞问题。
- **远光爆闪双通道升级：新增焕新车型 `0x3C2` 按键远光支持并修复 `0x249` 拨杆爆闪异常（#8）**（`ultra_strobe.h` / `ultra_recovery.h` / `zh-CN/dashboard_source.zh-CN.html` / `zh-CN/dashboard_demo.zh-CN.html` / `index_html.h` / `tests/ultra/runtime.cpp`）：
  - **支持 Model YL / Model Y Juniper / Model 3 Highland 方向盘按键远光**：新增 `P4_BODY 0x3C2` MUX 1（`d5[7:6] = 0x80`，保留透明字节 `d7` 与转向灯位）监听、手势识别（短按+长按 / 三连按）与覆写发送，焕新车型网页手动触发自动优先选择 `0x3C2`；
  - **修复 `0x249` 拨杆车型（如 21 款 Model 3）爆闪卡顿/漏闪**：记录 `uStrobeLastTxCtr` 消除半周期翻转时的重复滚码，将发送互斥锁获取由 `0` 提升至 `1 ms` 且遇忙自动重挂不丢边沿，并在停止爆闪时补发 1 帧干净的 OFF 释放帧；
  - 网页远光频闪面板同步升级为双通道模板与统计展示。
- **同步发布 ESP32-C5 与 ESP32-C6 双版本官方 OTA 固件**（均为 ESP32-P4 REV3.X + 32 MB Flash 中文版）。

### English
- **Suspend Torque Nag Killer During Auto Lane Changes to Prevent AP Disengagement (#10)** (`runtime_gate_pure.h`, `p4can_core_state.h`, `vehicle_logic.h`, `can_runtime.h`, `can_core.h`, `tests/ultra/runtime.cpp`):
  - Added `nagAlcInProgressPure()` / `nagLaneChangeBlocksPure()` to pause `0x370` steering-torque injection across all modes (A/B/C/H) while `0x399` reports an active lane change (`ALC = 9 / 10`) plus a **`1500 ms` lane-centering settle window** afterward, resetting any in-flight Mode H peak so injected torque never triggers Tesla's driver-override AP disengagement; reports `LANE_CHANGE` in Nag diagnostics (`Last Skip`).
- **Fixed Wink Thank-You Cadence, Swallowed Final Flash & Stuck-On Blinker (#8)** (`ultra_wink_wiper.h`, `tests/ultra/runtime.cpp`):
  - Always sends the final cancel tap unless fresh `0x3F5` explicitly proves driver hazard or opposite-direction takeover (fixing stuck-on final turn signals on Model YL when `0x3F5` is dark/stale);
  - Added `-120 ms` cold-start beat compensation on beat 0→1, `+150 ms` hold margin on the final flash before cancelling, and non-aborting `30 ms` retry (up to 15 attempts) on transient blinker-busy collisions.
- **Dual-Path High-Beam Strobe (`0x3C2` Button + `0x249` Stalk Reliability Fixes) (#8)** (`ultra_strobe.h`, `ultra_recovery.h`, dashboards, `index_html.h`, `tests/ultra/runtime.cpp`):
  - Added `P4_BODY 0x3C2` MUX 1 (`d5[7:6] = 0x80`, preserving opaque byte 7 and turn bits) gesture detection and TX for Model YL / Model Y Juniper / Model 3 Highland steering-wheel high-beam buttons, auto-preferred on refresh profiles for manual Web UI triggers;
  - Fixed `0x249` stalk strobe counter collisions (`uStrobeLastTxCtr` non-repeating rolling counter), upgraded TX barrier wait from `0` to `1 ms` with automatic edge re-arm on contention, and added a clean 1-frame OFF release pulse on stop.
- **Dual ESP32-C5 & ESP32-C6 OTA Release Binaries**: Shipped verified 32 MB Flash zh-CN OTA binaries for both C5 and C6 wireless co-processors.

---

## `v3.48.6-Ultra` — 2026-12-23

### 中文
- **首页「辅助驾驶」实时行车状态卡与整页排版精修**（`web_api.h` / `zh-CN/dashboard_source.zh-CN.html` / `zh-CN/dashboard_demo.zh-CN.html` / `index_html.h` / `tests/test_vehicle_overview.js`）：
  - **顶部「辅助驾驶」扩充为纯实车行车状态卡**：彻底移除参数开关类显示，直接读取车端 CAN `0x399` / `0x370` / `0x238` 实时遥测；状态徽标实时显示 `未开启 / 自动转向 / 自动转向受限 / NOA 导航 / FSD / 正在退出 / 故障`（激活时柔绿高亮，受限或触发手握告警时切琥珀提醒色）；
  - **动态行车提示行 + 三栏实车遥测**：
    - **当前路段**（`0x238`）：`高速导航` / `高速/快速路` / `城市导航` / `城市道路` / `临近匝道`；
    - **变道状态**（`0x399`）：`双侧可变` / `左侧可变` / `右侧可变` / `左变道中` / `右变道中` / `驶出高速` / `车道保持` / `侧方有车` / `实线禁止` / `未介入`；
    - **方向盘扭矩**（`0x370`）：实时等宽数值读数（如 `+0.35 Nm` / `0.00 Nm`）；
    - `web_api.h` 的 `homeFastSnapshotToJson()` 补齐 `alcValid / alcState / roadValid / roadHighway / roadNav / roadRamp / torqueValid` 实时字段，零额外轮询开销。
  - **全屏上下留白与节奏重整**：取消白色底板居中造成的顶部大空额，将「电池预热」卡片紧贴底板顶部同心圆角上移；放宽竖屏断点让 `390×736` 使用标准 `50px` 轻盈无套框 4×2 图标并配合 `flex: 1 + align-content: space-evenly` 均匀填满下半区，消除底部空洞；折叠屏展开（`717×512`）与横屏（`844×390`）左右双栏顶部对齐更工整；
  - 全部 **9 种分辨率 × 深/浅双主题（18 组渲染）** 及 **5 款车型 × 38 个面板** 通过 Playwright 自动化验收，并同步更新 README 首页截图与离线演示。
- **同步发布 ESP32-C5 与 ESP32-C6 双版本官方 OTA 固件**（均为 ESP32-P4 REV3.X + 32 MB Flash 中文版）。

### English
- **Home Live Autopilot Driving-Status Card & Full-Viewport Rhythm Polish** (`web_api.h`, `zh-CN/dashboard_source.zh-CN.html`, `zh-CN/dashboard_demo.zh-CN.html`, `index_html.h`, `tests/test_vehicle_overview.js`):
  - **Expanded Live Autopilot Card (Zero Setting Switches)**: Replaced the single-line Autopilot row with a rich live driving telemetry card fed directly by vehicle CAN frames (`0x399`, `0x370`, `0x238`), featuring live phase badge (soft green when active, amber highlight on warnings/restrictions), contextual live driving hint line, and a 3-column telemetry strip:
    - **Road Context (`0x238`)**: Highway Nav / Highway / City Nav / City Road / Off-Ramp;
    - **Lane Change (`0x399`)**: Both Open / Left Open / Right Open / Changing Left / Changing Right / Exiting Highway / Lane Keep / Obstacle / Solid Line / Standby;
    - **Steering Torque (`0x370`)**: Live tabular readout in `Nm`;
    - Added `alcValid`, `alcState`, `roadValid`, `roadHighway`, `roadNav`, `roadRamp`, and `torqueValid` to `homeFastSnapshotToJson()` with zero extra HTTP polling.
  - **Balanced Top-to-Bottom Layout Rhythm**: Anchored the Battery Preheat card tightly to the top rounded edge of the white deck (eliminating the empty top gap), kept clean unboxed 4×2 shortcut icons at `50px` on standard `390×736+` viewports, and distributed the 2×4 icon rows evenly across the lower deck (`flex: 1; align-content: space-evenly`) to remove dead bottom whitespace across portrait phones, Duo unfolded (`717×512`), landscape (`844×390`), and tablet (`768×1024`).
  - Verified across all **9 viewports × 2 themes** and **5 vehicle profiles × 38 panels** via Playwright; updated README screenshots and offline demo.
- **Dual ESP32-C5 & ESP32-C6 OTA Release Binaries**: Shipped verified 32 MB Flash zh-CN OTA binaries for both C5 and C6 wireless co-processors.

---

## `v3.48.5-Ultra` — 2026-12-21

### 中文
- **离车自动泊入（Model 3/Y）全链路深度修复与诊断增强**（`ultra_away_park.h` / `can_runtime.h` / `ultra_recovery.h` / 仪表盘 / `tests/ultra/runtime.cpp`）：
  - **`0x3A1` / `0x30A` 校验和种子自动学习**：内置 Model 3（`0x34`）、Model Y/YL（`0xC0`）与标准（`0xA4`）种子并支持任意常数加法种子双帧自动学习（同时拒绝非加法/CRC 帧），彻底解决 Model 3 开门瞬挂 P 挡问题；
  - **`0x3A1` 严格双路共享滚码校验**：仅在连续观测到 `≥ 2` 次 `mux 0` / `mux 1` 严格 `+1/+1` 交替后才启用 `sharedDualMux` 预锁，且计数器回显过滤仅作用于 `mux 0` 帧，避免误滤紧随其后的 `mux 1`；
  - **`0x102` 门锁全字段同步**：自动学习关门状态下 `frontLatchSwitch` 极性，清零拉手/内开关/执行器/持久标志位并完整保留后门状态；
  - **亚毫秒级响应与 `+15 ms` 单次周期内加固**：将 `ultraAwayParkObserve()` 提前至三路 CAN 接收首位，离车泊入激活期间 `canTaskNativeA` 启用低延迟让渡（将无计数器 `0x3C2` / `0x102` 响应延迟压缩至 `< 250 µs`），并在每帧原厂 `0x3C2` / `0x102` 后 `+15 ms` 补发恰好 1 帧状态同步，消除泊入中途漏帧告警；
  - **修复 `0x293` 周期重发滚码冻结**：重发节拍收敛为发起 `50 ms` / 泊入 `100 ms`，滚动计数器按上次成功发送值递增而非重复同一 `stockCtr + 1`；
  - **完成态 `400 ms` 防抖与运动期续期**：`DAS_autoParked` (`0x399` bit 25) 需持续 `≥ 400 ms` 且车速静止才判定 `DONE` 回放原厂帧；车辆移动期间自动续期 120 s 空闲倒计时；
  - **面板诊断增强**：离车泊入页「报文诊断」新增 `3A1` 种子、双路验证标记（`双路✓`）、最大发送间隔与模拟失败计数显示。
- **12V 常电休眠防唤醒加固 & 休眠门控诊断（#6）**（`eap_anti_restart.h` / `ultra_recovery.h` / `tests/ultra/startup.cpp`）：
  - 冷启动未收到原厂 `0x331` 前的盲发上限由 60 秒收紧至 **10 秒（`EAP_NR_BOOT_BLIND_MS`）**，避免车辆休眠期间模块重启被底盘常电节点背景帧触发长时间补发；
  - 原厂 `0x331` 断流 `≥ 6 秒`（休眠）后，需 2.5 秒内连续收到 **≥ 2 帧**原厂 `0x331` 确认车辆真正唤醒后才恢复 `eapNrTick()` 连续 20 Hz 补发（首帧仍由 `chinaRestoreEcho()` 即时回显），阻断休眠体检单帧引发的 13 分钟循环唤醒；
  - `/api/service-mode/stats` 的 `eap` 对象新增 `gate`（`0=off / 1=stock / 2=boot_prime / 3=sleep_blocked`）与 `gateName` 字段。
- **无限距离召唤（`0x309 → 0x3DB`）远程唤醒底盘直发修复（#5）**（`summon_range_unlock.h` / `tests/ultra/startup.cpp`）：
  - 解除 `0x3DB` 发送对 `p4CanAllRunning()`（要求 PARTY 唤醒）的依赖，改为与 `0x331` / R79 一致的 `P4_CHASSIS` 独立直发（`sruTransmitChassisDirect()`），互斥锁等待由 `0` 提升至 `1 ms`，修复 X170 远程唤醒召唤时 PARTY 未醒导致 `0x3DB` 被静默跳过的问题。
- **同步发布 ESP32-C5 与 ESP32-C6 双版本官方 OTA 固件**（均为 ESP32-P4 REV3.X + 32 MB Flash 中文版）。

### English
- **Walk-Away Autopark (Model 3/Y) End-to-End Reliability & Diagnostics Overhaul** (`ultra_away_park.h`, `can_runtime.h`, `ultra_recovery.h`, dashboards, `tests/ultra/runtime.cpp`):
  - **Auto-Learned Additive Checksum Seeds (`0x3A1` / `0x30A`)**: Built-in support for Model 3 (`0x34`), Model Y/YL (`0xC0`), and standard (`0xA4`) seeds plus 2-frame auto-learning for arbitrary constant additive seeds (rejecting CRC/non-additive frames), fixing immediate Park shift on door open on Model 3;
  - **Proven Shared-Counter Dual-Mux on `0x3A1`**: Only enables `sharedDualMux` pre-locking after observing `>= 2` strict `+1/+1` `mux 0`/`mux 1` transitions, and scopes counter-echo filtering strictly to `mux 0` driver frames;
  - **Complete `0x102` Door Status Sync**: Learns closed `frontLatchSwitch` polarity, clears handle/interior-switch/actuator/persist bits while preserving rear door bits;
  - **Sub-Millisecond Echo & `+15 ms` Single Mid-Period Reinforcement**: Promoted `ultraAwayParkObserve()` to first callback across all 3 CAN paths, added cooperative low-latency yielding in `canTaskNativeA` while Walk-Away Autopark is active (`< 250 µs` echo latency on counterless `0x3C2` / `0x102`), and added a single `+15 ms` reinforcement per stock frame to eliminate mid-parking drop-outs;
  - **Fixed `0x293` Frozen Resend Counter**: Advances rolling counter sequentially from last accepted TX (`uAp293LastCtr + 1`) at `50 ms` (`BEGIN`) / `100 ms` (`PARKING`);
  - **Sustained `400 ms` `DONE` Debounce & Motion-Safe Timeout**: Requires `DAS_autoParked` (`0x399` bit 25) to hold for `>= 400 ms` while stationary before restoring stock frames; refreshes the 120 s idle auto-disarm timer while moving;
  - **Expanded Dashboard Diagnostics**: Displays `3A1` seed, verified dual-mux badge (`双路✓`), max TX gap, and simulation failure count.
- **12V Constant-Power Sleep-Wake Hardening & Gate Telemetry (#6)** (`eap_anti_restart.h`, `ultra_recovery.h`, `tests/ultra/startup.cpp`):
  - Capped the cold-boot pre-`0x331` blind prime window from 60 s to **10 s (`EAP_NR_BOOT_BLIND_MS`)**;
  - After a `>= 6 s` sleep gap, requires `>= 2` stock `0x331` frames within 2.5 s before resuming continuous 20 Hz `eapNrTick()` replay so single-frame sleep checks cannot trigger wake loops;
  - Added `gate` (`0=off / 1=stock / 2=boot_prime / 3=sleep_blocked`) and `gateName` to `/api/service-mode/stats`.
- **Infinite-Range Summon (`0x309 → 0x3DB`) Partial-Wake Direct CHASSIS TX (#5)** (`summon_range_unlock.h`, `tests/ultra/startup.cpp`):
  - Removed the `p4CanAllRunning()` requirement so `0x3DB` transmits directly on `P4_CHASSIS` even while `PARTY` CAN is still asleep during remote Summon wake on X170, and increased barrier mutex wait from `0` to `1 ms`.
- **Dual ESP32-C5 & ESP32-C6 OTA Release Binaries**: Shipped verified 32 MB Flash zh-CN OTA binaries for both C5 and C6 wireless co-processors.

---

## `v3.48.4-Ultra` — 2026-12-19

### 中文
- **首页「常用功能」升级为 2×4 八宫格自定义布局并精调全尺寸间距**（`zh-CN/dashboard_source.zh-CN.html` / `zh-CN/dashboard_demo.zh-CN.html` / `index_html.h` / `tests/test_vehicle_overview.js`）：
  - 在保持原有首页清爽层次的基础上，将底部「常用功能」由单排 4 项扩展为 **2 排 × 4 列共 8 项快捷入口**（默认：**氛围灯 / 加速计时 / 自动驾驶 / 进阶设置 / 动力模式 / 眨眼雨刮 / 远光频闪 / 离车泊入**），每个图标配色区分、单行对齐；
  - 「编辑常用功能」同步扩容至 8 槽位，新增动力模式、眨眼雨刮、远光频闪、离车泊入、无限召唤、智能换挡、R79 模式、服务模式与固件更新等可固定项，并自动无损迁移旧版 4 格浏览器配置（保留原前 4 项并自动补齐第 2 排）；
  - 精细重调竖屏手机（含 `320×568`、`375×667`、`390×736`、`390×844`、`430×932`、`492×623`）与折叠屏展开/横屏（`717×512`、`844×390`、`768×1024`）共 **9 种视口 × 深浅双主题** 的纵向节奏与图标尺寸，全部通过 Playwright 零遮挡、零溢出回归校验，并同步更新 README 首页截图。

### English
- **Home "Quick Shortcuts" Expanded to 2×4 (8 Slots) with Balanced Multi-Viewport Polish** (`zh-CN/dashboard_source.zh-CN.html`, `zh-CN/dashboard_demo.zh-CN.html`, `index_html.h`, `tests/test_vehicle_overview.js`):
  - Expanded Home Quick Shortcuts from 1×4 to a crisp **2×4 (8-item) grid** (defaults: Ambient Light, Drag Timer, Autopilot, Advanced Lab, Drive Modes, Wink/Wiper, High-Beam Strobe, Walk-Away Autopark) with distinct icon tints and uniform single-line labels;
  - Upgraded the pin editor to 8 slots, added Drive Modes, Wink/Wiper, Strobe, Walk-Away Autopark, Infinite Summon, SmartShift, R79, Service Mode, and OTA to the pinnable pool, and seamlessly auto-migrated existing v2 4-pin browser preferences to v3;
  - Tuned vertical rhythm and tile sizing across **9 viewports × 2 themes** (`320×568` through `430×932`, Duo unfolded `717×512`, short landscape `844×390`, tablet `768×1024`) with zero bottom-nav overlap verified by Playwright.

---

## `v3.48.3-Ultra` — 2026-12-19

### 中文
- **彻底修复网页 OTA 选文件假断开、ESP32-C5 SDIO 冲突掉 Wi-Fi 与失败后模块假死问题**（`web_api.h` / `ultra_ambient_ble.h` / `s3xy_ble.h` / `eap_anti_restart.h` / `ultra_wifi_sleep.h` / `Tesla-P4CAN-Ultra.ino` / 仪表盘）：
  - **修复选 `.bin` 文件立即显示「已断开」**：在 `pollTick()` 补齐遗漏的 `panelOta` 2.5 s 心跳保活分支，并在选择 `.bin` 文件返回页面（`file.onchange`）时立即补发心跳，彻底消除 iOS/Android 文件选择器暂停页面超过 4.2 秒后状态栏假断开；
  - **OTA 前彻底静默并发 BLE 与后台 Flash 写入**：`UPLOAD_FILE_START` 停 CAN 后自动断开并停泊氛围灯 `ultraAmbientTask` 与 S3XY `s3xyMapperTask`（最长等待 1.2 s 确认停泊），并在 `otaInProgress / canMaintenanceActive()` 期间暂停 `loop()` 中的 NVS 持久化、温度采样与 Wi-Fi 空闲休眠，杜绝 2.4 GHz 蓝牙扫描/发包与 1.7 MB Wi-Fi OTA 抢占 ESP32-C5 同一 SDIO 通道；
  - **OTA 写入协作让渡与栈扩容**：每接收 ~2.8 KB（横跨每次 4 KB Flash 写入与 64 KB 块擦除）调用一次 `vTaskDelay(1)` 让渡 Core 0 给 IDLE 看门狗与 ESP-Hosted SDIO/lwIP 流控；SoftAP 启动后显式 `WiFi.setSleep(false)`；`webTask` 栈从 `8192 B` 扩容至 `12288 B`；
  - **OTA 失败/卡死双保险自动重启自愈**（`otaFailsafeRebootTick()`）：一旦进入维护停 CAN 后发生上传中断或写入失败，保留 8 秒供浏览器拉取 `/api/ota/status` 诊断后自动安全重启；若极端情况下 ESP32-C5 SDIO 卡死导致 `webTask` 超过 45 秒无字节进展，Core 1 `loop()` 自动触发 `ESP.restart()` 经 GPIO54 硬件复位 ESP32-C5，约 10 秒内自动恢复 Wi-Fi 热点与三路 CAN，再也无需等车辆休眠断电。

### English
- **Root-Cause Fix for Web OTA Fake Disconnect, ESP32-C5 SDIO Wi-Fi Drop & Post-Failure Module Hang** (`web_api.h`, `ultra_ambient_ble.h`, `s3xy_ble.h`, `eap_anti_restart.h`, `ultra_wifi_sleep.h`, `Tesla-P4CAN-Ultra.ino`, dashboards):
  - **Fixed Fake "Disconnected" Badge on File Picker**: Added the missing `panelOta` heartbeat branch to `pollTick()` and triggered an immediate `fetchHeartbeat()` on `file.onchange` so returning from iOS/Android native file sheets never leaves the header stuck on disconnected;
  - **BLE & Background Flash Quiesce During OTA**: Park and disconnect `ultraAmbientTask` and park `s3xyMapperTask` (waiting up to 1.2 s before `Update.begin()`), and pause background `loop()` NVS/sensor/Wi-Fi-sleep ticks during `otaInProgress` / `canMaintenanceActive()` so ESP32-C5 2.4 GHz radio and 40 MHz SDIO are fully dedicated to the 1.7 MB OTA transfer;
  - **Cooperative OTA Pacing & Stack Headroom**: Yield `vTaskDelay(1)` every ~2.8 KB during `UPLOAD_FILE_WRITE` across 4 KB writes / 64 KB block erases to keep Core 0 IDLE WDT and ESP-Hosted SDIO/lwIP flow control healthy; call `WiFi.setSleep(false)` on AP start; expand `webTask` stack from `8192 B` to `12288 B`;
  - **Self-Healing Auto-Reboot Failsafe** (`otaFailsafeRebootTick()`): After an aborted/failed OTA past `prepareCanForMaintenance()`, wait 8 s for the browser to fetch `/api/ota/status` diagnostics and then automatically reboot (`restartP4CanSafely()`), plus a Core 1 45 s zero-progress stall failsafe (`ESP.restart()`) that hardware-resets ESP32-C5 via GPIO54 and restores both Wi-Fi AP and all 3 CAN buses without waiting for vehicle sleep.

---

## `v3.48.2-Ultra` — 2026-12-18

### 中文
- **智能氛围灯细粒度独立联动与独立自定义配色**（`ultra_ambient_config.h` / `ultra_ambient_ble.h` / `web_api.h` / 仪表盘）：
  - 将原 5 组捆绑联动彻底拆分为 **9 项完全独立的开关**：**地板电/急加速**、**强动能回收**、**AP 自动辅助转向**、**NOA 领航辅助**、**转向灯/双闪**、**眨眼致谢**、**R 挡倒车警示**、**P 挡迎宾光效**、**车辆休眠自动熄灯**（例如可只开「加速变红」而关闭「回收变绿」，或只开「R 挡警示」而关闭「P 挡迎宾」）；
  - 为全部 8 项彩色联动场景配备**独立圆形调色盘**，支持 1600 万色自定义与一键 **「恢复默认联动配色」**，转向/眨眼脉冲闪烁自动按所选 RGB 生成明暗呼吸；
  - 新增 **2.5 秒联动色灯带实时预览**：即使挂 P 挡驻车调色，点选任意联动色圆点也会立即在车内灯带点亮预览 2.5 秒后自动恢复正常；
  - NVS 存储平滑升级至 `ambCfg2`（97 字节、读回校验），OTA 升级后自动从旧版 `ambCfg1` 或旧独立键无损迁移（保留已绑定灯带 MAC/名称与既有设置），并补充主机回归单测。

### English
- **Fine-Grained Ambient Light CAN Sync & Per-Trigger Custom Colors** (`ultra_ambient_config.h`, `ultra_ambient_ble.h`, `web_api.h`, dashboards):
  - Split the 5 bundled triggers into **9 independent toggles**: **Kickdown/Hard Accel**, **Strong Regen**, **AP Autosteer**, **NOA**, **Turn Signals/Hazard**, **Wink Thank-You**, **Reverse Alert**, **Park Welcome**, and **Sleep Auto-Off**;
  - Added an **independent RGB color picker** for every color-driven trigger (8 total) plus one-tap **Reset Default Sync Colors** and dynamic dim-pulse shading for Turn/Wink;
  - Added **2.5 s live strip preview** whenever any trigger color is edited while parked;
  - Upgraded verified NVS blob to `ambCfg2` (97 bytes) with seamless lossless auto-migration from `ambCfg1` and legacy keys while preserving bound BLE strip identity.

---

## `v3.48.1-Ultra` — 2026-12-18

### 中文
- **离车自动泊入实车 5 项根因彻底修复**（`ultra_away_park.h` / `ultra_recovery.h` / `tests/ultra/runtime.cpp`）：
  - **修复 `0x39B` 串扰覆盖 `0x399` 泊车标志**：仅解析 `0x399 DAS_status`（`ready / parked / waitBrake`），彻底移除误将 `0x39B DAS_status2` 字节 3 写入同一标志位导致的 20 Hz 抖动与瞬退故障；
  - **修复离座/安全带/关门模拟生效时机**：开启离车泊入总开关后即允许紧跟原厂帧回发 `0x30A / 0x3A1 / 0x3C2 / 0x102 / 0x2E1` 伪装帧（不再死等车辆先移动 50 ms），完整支持「车机点开始 + 解安全带下车走人」与「下车后手机点发起」两种实车流程；
  - **兼容纯视觉自动泊车**：解除对旧版超声波 `0x24E` 车位报文的硬阻断，原厂 `0x293` 高 4 位为 0 时统一发送实车验证开始码 `12`；
  - **移除泊车中误报故障**：进入 `BEGIN / PARKING` 后不再因 `DAS_autoparkReady` 从 `1→0`、`waitBrake` 变化或自动换挡短暂经过 `N` 挡而中断；
  - **恢复非阻塞 3 轮递增滚码原厂回放**：泊入完成（`0x399 parked=1`）、中止或关总开关后自动停止伪装并回放原厂帧，保障离车自动锁车与锁车闭窗。
- **折叠屏展开（Duo / Fold）与横屏双栏响应式适配**（`zh-CN/dashboard_source.zh-CN.html` / `zh-CN/dashboard_demo.zh-CN.html` / `index_html.h`）：
  - `≥ 540px` 解除 520 px 窄条限制并自适应扩展至 `min(920px, 100%)`，消除展开屏左右黑边；
  - `≥ 640px` 首页自动切换为等高紧凑双栏座舱卡片（左侧行车仪表 + 辅助驾驶，右侧电池预热 + 2×2 快捷入口），功能页自动切换双栏卡片网格，短横屏（如 `844×390`）零裁切防遮挡；`< 540px` 竖屏手机 100% 保持原样。

### English
- **Walk-Away Autopark 5 Real-Vehicle Root-Cause Fixes** (`ultra_away_park.h`, `ultra_recovery.h`, `tests/ultra/runtime.cpp`):
  - **Isolated `0x399` Decoding**: Stopped `0x39B` (`DAS_status2`) from overwriting `0x399` (`DAS_status`) autopark flags (`ready / parked / waitBrake`) at 20 Hz;
  - **Fixed Seat/Belt/Door Simulation Gating**: Enabled follow-echo spoofing (`0x30A / 0x3A1 / 0x3C2 / 0x102 / 0x2E1`) immediately when the master toggle is ON (instead of waiting until after vehicle motion), supporting both touchscreen-Start walk-away and phone-triggered Start;
  - **Tesla Vision Autopark Compatibility**: Removed hard blocking on legacy USS `0x24E` slot frames and restored proven `0x293` start code `12` when stock direction nibble is `0`;
  - **Eliminated False Mid-Maneuver Faults**: Prevented premature `UAP_FAULT` when `DAS_autoparkReady` transitions `1→0` or autopark shifts briefly through `N`;
  - **Restored Non-Blocking 3-Pass Stock Replay**: Cleanly replays stock seat/belt/door frames with advancing counters on `DONE`, `ABORT`, or toggle OFF so Walk-Away Lock engages reliably.
- **Foldable Unfolded (Duo / Fold) & Landscape Responsive Layout** (`zh-CN/dashboard_source.zh-CN.html`, `zh-CN/dashboard_demo.zh-CN.html`, `index_html.h`):
  - Expanded shell container smoothly up to `920px` at `>= 540px` to eliminate narrow-column sidebars on unfolded screens;
  - Added compact 2-column cockpit Home grid, 2-column Features tile grid, and short-landscape (`max-height: 560px`) anti-clipping tuning at `>= 640px` while keeping narrow phones (`< 540px`) pixel-identical.

---

## `v3.48.1-Ultra-rc2` — 2026-12-18

### 中文
- **全新中文首页、预热控制与四栏导航重构**（`zh-CN/dashboard_source.zh-CN.html` / `zh-CN/dashboard_demo.zh-CN.html` / `index_html.h`）：
  - 首页集中展示车速、挡位、驾驶模式、电量、即时充放电功率（蓝放绿充）与辅助驾驶模式，并支持一键进入全屏 HUD 与电池健康体检；
  - 电池预热支持在首页直接启停、查看当前均温和调整停止温度；首页与详情页共用设备反馈，明确区分「等待车辆信号 / 等待加热反馈 / 加热中」，防止重复提交与迟到回包覆盖新状态；
  - 新增「常用功能」4 个自定义快捷入口（默认：氛围灯、加速计时、自动驾驶功能设置、进阶功能设置），按车型保存在浏览器中并支持排序与编辑；
  - 底部导航重构为 **首页 / 功能 / 车况 / 设置** 四栏，顶栏支持按名称、旧名称与缩写全局模糊搜索（搜索重置项仅定位到设置页，保留安全确认）；同步新增浏览器端 Playwright 回归测试 `tests/test_vehicle_overview.js`。
- **离车自动泊入状态与中止反馈统一**（`ultra_away_park.h` / `web_api.h`）：统一泊入状态机、挡位来源和中止反馈；等待制动和等待车位期间不发起控制输出；中止请求遇总线忙时短时重试，并明确区分本地停止、待入队与失败状态。
- **SmartShift 输入竞态与灯光合成修正**（`automatic_shift/` / `lighting/lighting_runtime.h`）：修正自动换挡重复模板与输入竞态问题，优化车灯状态合成路径。
- **S3XY 蓝牙按键调度隔离**（`s3xy_ble.h`）：将 S3XY 按键动作执行与扫描流程解耦隔离；适配 ESP32-C5/C6 最多 3 路并发 BLE 连接上限，连接满时排队等待名额而不踢掉已连接设备，完整保留按键注册与氛围灯绑定。
- **氛围灯配置校验持久化**（`ultra_ambient_ble.h` / `ultra_ambient_config.h` / `ultra_storage_guard.h`）：将分散旧键迁移为带读回校验的单条结构化存储记录（首次保存前兼容读取旧键），普通功能重置继续保留灯带绑定。
- **遥测断流、电池格式与恢复代次修复**（`eap_anti_restart.h` / `ultra_battery_health.h` / `ultra_board_diag.h` / `ultra_drive_modes.h` / `ultra_hud_drag.h` / `ultra_recovery.h`）：修正底盘补发静默/过期来源/超时节流与重获取计时、遥测断流计时、旧版电池容量格式冲突、配置写入失败处理及重启黑匣子延迟记录。
- **回归测试与构建校验增强**（`tests/test_rc2_boundaries_host.py` / `tests/ultra/`）：新增 `rc2` 边界条件主机回归用例与 C5/C6 构建校验。

### English
- **Redesigned Chinese Home Dashboard, Unified Preheat & 4-Tab Navigation** (`zh-CN/dashboard_source.zh-CN.html`, `zh-CN/dashboard_demo.zh-CN.html`, `index_html.h`):
  - Unified Home view displaying live speed, gear, drive mode, SOC, instantaneous charge/discharge power (blue discharge / green regen), and active driving assistance mode, with one-tap access to Fullscreen HUD and Battery Health;
  - Direct Home-screen battery preheating toggle, live pack average temperature, and cutoff temperature picker sharing unified device feedback (`Waiting for signal` / `Waiting for heating` / `Heating`) with duplicate-submit and stale-response guards;
  - Customizable 4-slot **Quick Shortcuts** per vehicle profile (defaults: Ambient Lighting, Drag Timer, Driver Assistance Settings, Advanced Settings);
  - Reorganized 4-tab navigation (**Home / Features / Vehicle Status / Settings**) with global fuzzy search across current/legacy names and abbreviations, plus comprehensive Playwright UI regression coverage (`tests/test_vehicle_overview.js`).
- **Unified Walk-Away Autopark State & Abort Feedback** (`ultra_away_park.h`, `web_api.h`): Unified autopark state transitions, gear source attribution, and abort responses; suppresses control output while waiting for brake or parking slot; adds short busy-retry on abort requests with explicit differentiation between local stop, queued, and failed outcomes.
- **SmartShift Race & Lighting Composition Fixes** (`automatic_shift/`, `lighting/lighting_runtime.h`): Fixed SmartShift duplicate-template/input race conditions and refined lighting state composition.
- **Isolated S3XY BLE Button Scheduling** (`s3xy_ble.h`): Separated S3XY button action dispatch from BLE scanning; respects the 3-connection ESP32-C5/C6 BLE limit by waiting for a free slot instead of evicting connected peers while preserving all button mappings and ambient bindings.
- **Verified Ambient Light Storage Migration** (`ultra_ambient_ble.h`, `ultra_ambient_config.h`, `ultra_storage_guard.h`): Migrated scattered ambient NVS keys to a single read-back-verified record (preserving legacy read fallback prior to first save) while keeping strip bindings intact across standard feature resets.
- **Telemetry Drop, Battery Format & Recovery Fixes** (`eap_anti_restart.h`, `ultra_battery_health.h`, `ultra_board_diag.h`, `ultra_drive_modes.h`, `ultra_hud_drag.h`, `ultra_recovery.h`): Fixed chassis replay quiet/stale-source/throttle handling, telemetry dropout timers, legacy BMS capacity format conflicts, NVS write-failure guards, and deferred black-box logging.
- **Expanded Host Regression Suite** (`tests/test_rc2_boundaries_host.py`, `tests/ultra/`): Added `rc2` boundary host regression tests and C5/C6 build verification coverage.

---

## `v3.48.1-Ultra-rc1` — 2026-12-18

### 中文
- **安全门控与冷启动权威性收紧**（`Tesla-P4CAN-Ultra.ino` / `ultra_fast_boot.h` / `ultra_away_park.h` / `eap_anti_restart.h`）：
  - 启动时强制以真实 NVS 中的 USB 被动模式、车型配置和有效 CAN GPIO 为准，缺底盘实车流量时不主动盲发 `0x331`；
  - 离车泊入收紧为必须检测到当前会话的车位、停稳和就绪反馈才激活，挂 P 挡后核对完成信号，关闭/故障时直接停止覆盖且不回放陈旧车门/座椅帧；
  - Model Y L 的 CAN 2 保持硬件只听模式，网页端明确标注不支持的控制项；默认底盘引脚统一为 `22/23`（优先保留已有自定义记录）。
- **配置重置范围统一**（`ultra_recovery.h` / `web_api.h` / `nvs_keep_ble_reset_pure.h`）：普通功能重置覆盖 Ultra 配置并保留氛围灯绑定、0–100 最佳成绩与重启黑匣子；保留 S3XY 的 NVS 重置清理 Ultra 数据；USB 只读模式与 CAN 引脚独立保留。
- **0–100 成绩防热路径持久化**（`Tesla-P4CAN-Ultra.ino` / `ultra_hud_drag.h`）：新增 `ultraDragSavePbIfDirty()`，在 `loop()` 中安全落盘历史最佳成绩。
- **自动化回归与双语构建体系**（`tools/run_regression.py` / `tools/hosted_sdk_3.3.12.json` / `tools/verify_p4_twai.py` / `tests/ultra/`）：完善中英文仪表盘独立构建流程、C5/C6 依赖清单校验与端到端主机/Playwright UI 回归测试。

### English
- **Tightened Safety Gates & Authoritative Boot Configuration** (`Tesla-P4CAN-Ultra.ino`, `ultra_fast_boot.h`, `ultra_away_park.h`, `eap_anti_restart.h`):
  - Enforced authoritative NVS reads at boot for USB passive mode, vehicle profile, and valid CAN GPIOs; disabled blind `0x331` transmission before real chassis CAN traffic is observed;
  - Tightened Walk-Away Autopark admission to require current-session slot, standstill, and readiness confirmation, plus completion verification in Park; stops overrides cleanly on disable/fault without replaying stale door/seat frames;
  - Kept Model Y L CAN 2 in hardware listen-only mode with clear UI capability indicators; standardized default chassis pins to GPIO `22/23` while preserving custom overrides.
- **Unified Reset Semantics** (`ultra_recovery.h`, `web_api.h`, `nvs_keep_ble_reset_pure.h`): Feature reset now covers Ultra settings while preserving ambient bindings, drag-timer PBs, and reboot black-box records; keep-BLE NVS reset clears Ultra data while keeping USB passive flag and GPIO wiring intact.
- **Safe Off-CAN Drag PB Persistence** (`Tesla-P4CAN-Ultra.ino`, `ultra_hud_drag.h`): Moved best-run NVS persistence to `ultraDragSavePbIfDirty()` inside `loop()`.
- **Regression & Bilingual Build Tooling** (`tools/run_regression.py`, `tools/hosted_sdk_3.3.12.json`, `tools/verify_p4_twai.py`, `tests/ultra/`): Added full host C++17/Python/Playwright regression suite, separate zh-CN/en dashboard builds, and C5/C6 dependency manifests.

---

## `v3.48.0-Ultra` — 2026-12-18

### 中文
- **三路核心功能非递归互斥锁重入根治 + X170 常电休眠安全**（`eap_anti_restart.h` / `ultra_strobe.h` / `summon_range_unlock.h` / `service_settings.h`）：
  - 彻底修复 `eapNrTick()`、`ultraStrobeTick()`、`sruTick()` 在持有非递归 `canTxBarrierMutex` 时重入调用 `canTxEpochSnapshot()` 导致 `epoch` 恒为 0、100% 静默拒发的根因缺陷，同步解决 **P 挡频繁热重启**、**远光爆闪失效**、**无限距离召唤 10 Hz 心跳失效**；
  - `chinaRestoreEcho()` 改为仅检查 `p4CanOnline[P4_CHASSIS]` 直发底盘总线，消除 P 挡下 `P4_PARTY` 休眠造成的阻塞；
  - 新增 X170 常电休眠防唤醒保护及车端 `0x331` 断流超 `6 s`（MCU 重启）自动重武装抢发窗口。
- **新增离车自动泊入（Walk-Away Autopark）**（`ultra_away_park.h` / `can_runtime.h` / `web_api.h` / 仪表盘）：
  - 独立安全状态机（默认开机关闭、单次会话有效、不写 NVS，与漂移/越野/关闭 ESP 互锁）；
  - 完整接入 `0x30A / 0x3A1 / 0x3C2 / 0x102 / 0x2E1` 五路车身状态报文（含滚码计数、CRC 校验与 `0x39B` 兜底），支持非阻塞收尾回放、TX 失速复位、故障自动回正与前端 400 ms 高频状态轮询。
- **WebServer 防卡死自愈看门狗 + `ETag` 304 缓存 + 低堆保护**（`web_api.h` / `Tesla-P4CAN-Ultra.ino`）：
  - 基于 `WebServer` 中间件 + Core 1 `loop()` 的跨核零额外任务栈看门狗（`webWdgMutex` 严格序列化 `fd` 生命周期，杜绝 ABA 竞态），对锁屏/断网死连接自动 `shutdown(fd, SHUT_RDWR)` 破僵，完全豁免 `/update` OTA 并放宽 CSV 导出上限；
  - 主页 HTML、图标与字体启用含 `FW_VERSION` 的 `ETag` + `If-None-Match` 304 协商缓存（OTA 后自动破缓存）；
  - 重型 JSON 接口内置低堆内存 `503` 熔断，新增零堆分配健康诊断接口 `GET /api/system/heap`。

### English
- **3-in-1 Non-Recursive Mutex Re-Entry Root Fix & X170 Sleep Safety** (`eap_anti_restart.h`, `ultra_strobe.h`, `summon_range_unlock.h`, `service_settings.h`):
  - Eliminated non-recursive `canTxBarrierMutex` re-entry caused by calling `canTxEpochSnapshot()` while holding the barrier lock in `eapNrTick()`, `ultraStrobeTick()`, and `sruTick()`, resolving silent 100% TX drops for **P-gear anti-reboot**, **high-beam strobe**, and **10 Hz Summon range unlock heartbeat**;
  - Updated `chinaRestoreEcho()` to gate strictly on `p4CanOnline[P4_CHASSIS]` and transmit directly to the chassis controller so sleeping `P4_PARTY` in Park never blocks `0x331` echoes;
  - Added X170 constant-power sleep protection and 6 s mid-session MCU reboot auto-rearm.
- **Walk-Away Autopark Engine & UI** (`ultra_away_park.h`, `can_runtime.h`, `web_api.h`, dashboards):
  - Added session-only (boot-OFF, non-NVS) Walk-Away Autopark state machine with drive-mode interlocks (Drift/Off-Road/ESP-Off);
  - Wired `0x30A / 0x3A1 / 0x3C2 / 0x102 / 0x2E1` (with rolling counters, CRC checksums, multi-bus routing, and `0x39B` fallback), non-blocking stock restoration, per-session TX stall reset, fault auto-recovery, and 400 ms UI polling.
- **WebServer Anti-Hang Watchdog, `ETag` 304 Caching & Low-Heap Guard** (`web_api.h`, `Tesla-P4CAN-Ultra.ino`):
  - Added Core 0 middleware + Core 1 `loop()` watchdog (zero extra task RAM, `webWdgMutex`-serialized `fd` ownership eliminating ABA races) to break wedged sockets via `shutdown(fd, SHUT_RDWR)` while exempting `/update` OTA and extending CSV export ceilings;
  - Enabled `ETag` + `If-None-Match` 304 revalidation (with `FW_VERSION` cache busting) on HTML, icon, and fonts;
  - Added `503 low-heap` protection on heavy JSON routes and a zero-allocation `GET /api/system/heap` endpoint.

---

## `v3.47.0-Ultra` — 2026-12-15

### 中文
- **CAN 局部唤醒与单总线静默有界恢复**（`can_core.h` / `can_runtime.h`）：彻底修复驻车/哨兵模式局部唤醒或冷启动局部唤醒时每 10 秒无限硬重启三路 TWAI 控制器的循环问题；3 次有界重试耗尽后切入低扰动被动休眠等待，待全总线恢复或真实完全静默后再自动重武装。
- **`0x331` 字节 0 四模式策略切换 + 64 条原始帧日志导出**（`service_settings.h` / `eap_anti_restart.h` / `web_api.h`）：新增 NVS 断电记忆的 `0x331` byte0 模式切换（`0x1B 默认` / `0x12` / `低3位=3 保留Base` / `低3位=2 保留Base`），同步覆盖即时回显、20 Hz 补发与冷启动快照；被动记录最近 64 条原厂/覆写 `0x331` 帧并支持一键导出 CSV。

### English
- **Bounded Partial-Wake CAN Recovery** (`can_core.h`, `can_runtime.h`): Fixed infinite 10 s triple-TWAI hard-reinit loops during Sentry/parked partial-wake or cold-boot single-bus silence; after 3 bounded retries, enters low-disturbance passive sleep wait and re-arms automatically on full recovery or genuine all-bus silence.
- **`0x331` Byte-0 4-Mode Selector & 64-Entry CSV Logger** (`service_settings.h`, `eap_anti_restart.h`, `web_api.h`): Added NVS-persisted `0x331` byte-0 override modes (`0x1B`, `0x12`, `low3=3`, `low3=2`) synchronized across echo, 20 Hz replay, and fast-boot cache, plus a passive 64-entry `0x331` ring buffer with CSV download.

---

## `v3.46.0-Ultra` — 2026-12-12

### 中文
- **智能蓝牙氛围灯多协议扩展**（`ultra_ambient_ble.h`）：新增支持 **LED DMX 00/01/03 (`7B FF ... BF`)** 与 **LED DMX 02/04 (`7B ... BF`)** 协议（`0xFFF0/0xFFF3`），与原有 **LED BLE / XCP (`7E ... EF`, `0xFFE0/0xFFE1`)** 统一支持按蓝牙设备名自动识别与手动切换。
- **P 挡防重启与 BLE 栈稳定性加固**（`service_settings.h` / `eap_anti_restart.h` / `ultra_ambient_ble.h`）：`0x331` 即时回显改用 2 ms 有界等待并将 NVS 持久化移出 CAN 接收热路径；氛围灯 BLE 任务栈扩容至 10 KB 并加严断连防竞态保护。

### English
- **Expanded BLE Ambient Light Protocols** (`ultra_ambient_ble.h`): Added **LED DMX 00/01/03 (`7B FF ... BF`)** and **LED DMX 02/04 (`7B ... BF`)** (`0xFFF0/0xFFF3`) alongside **LED BLE / XCP (`7E ... EF`)**, with automatic device-name protocol detection and manual override.
- **P-Gear Anti-Reboot & BLE Stack Hardening** (`service_settings.h`, `eap_anti_restart.h`, `ultra_ambient_ble.h`): Switched `0x331` echo to bounded 2 ms TX wait, moved NVS persistence off the CAN RX hot path, expanded the ambient BLE task stack to 10 KB, and tightened disconnect race guards.

---

## `v3.45.0-Ultra` — 2026-12-11

### 中文
- **智能 CAN 联动蓝牙氛围灯（首发）**（`ultra_ambient_ble.h`）：ESP32-P4/C5 作为 BLE 主机直连第三方 XCP/LED BLE（`0xFFE0/0xFFE1`）车载氛围灯；网页端提供 1600 万色调色盘、7 大精选主题、亮度/流光模式/速度 NVS 记忆及一键「临时释放蓝牙」；支持 **AP/NOA 冰蓝青、地板电赛道红/强回收翡翠绿、转向与眨眼闪绿、P 挡暖白迎宾/R 挡警戒橙、CAN 休眠自动熄灯** 五大独立实时联动。

### English
- **Smart BLE Ambient Light with Tesla CAN Sync (Initial Release)** (`ultra_ambient_ble.h`): Direct ESP32-P4/C5 BLE central control for third-party XCP/LED BLE (`0xFFE0/0xFFE1`) ambient light strips with RGB color wheel, 7 presets, NVS persistence, one-click temporary BLE release, and 5 real-time CAN triggers (AP/NOA, Kickdown/Regen, Turn/Wink, P/R gear, and CAN sleep auto-off).

---

## `v3.44.0-Ultra` — 2026-12-10

### 中文
- **CAN-First 极速冷启动快照**（`ultra_fast_boot.h`）：单条带 `FW_VERSION` 哈希与 IEEE CRC32 校验的 NVS 快照，冷启动约 3–8 ms 拉起三路原生 TWAI CAN 控制器（早于 Wi-Fi/BLE 初始化），保留完整校验与安全模式回退。
- **ESP32-P4 芯片热监控 & 12 次重启黑匣子**（`ultra_board_diag.h`）：启用 ESP32-P4 片内温度传感器（`-10~80°C` / `20~100°C` 自动宽温换挡），顶栏常驻芯片温度徽章；通过 `RTC_NOINIT_ATTR` 断电前快照持久化记录最近 12 次重启原因、运行时长、异常前温度、堆内存与冷启动 CAN 上线耗时。

### English
- **CAN-First Fast-Boot Snapshot** (`ultra_fast_boot.h`): Single `FW_VERSION`-hashed, IEEE CRC32-verified NVS snapshot that brings up all 3 native TWAI CAN controllers in ~3–8 ms before Wi-Fi/BLE initialization, with full fallback safety.
- **ESP32-P4 Chip Thermal Monitor & 12-Boot Black-Box** (`ultra_board_diag.h`): On-die temperature sensor with automatic dual-range switching (`-10..80°C` / `20..100°C`), persistent top-bar thermal badge, and `RTC_NOINIT_ATTR` black-box recording the last 12 resets (reason, uptime, pre-reset temperature, free heap, and CAN boot latency).

---

## `v3.43.0-Ultra` — 2026-12-08

### 中文
- **远光爆闪 `0x249` 自动 CRC/DLC 与原厂滚码同步**（`ultra_strobe.h`）：严格跟随原厂滚码计数器并自动适配 DLC 与校验字节，杜绝计数器漂移失步。
- **脱困打滑模式 + 漂移退出 3 秒显式回正**（`ultra_drive_modes.h`）：新增可自由开关的脱困打滑 Slip Start（`mode=1`）；关闭 P 挡 Dyno 漂移模式后自动持续 3 秒显式下发 `NORMAL` 恢复报文，修复关闭后 ESP 不可用无法恢复的问题。

### English
- **Stock-Synced Auto-CRC/DLC `0x249` High-Beam Strobe** (`ultra_strobe.h`): Synchronized rolling counter with automatic DLC/checksum adaptation to eliminate counter runaway.
- **Slip Start (`mode=1`) & 3 s Explicit NORMAL Restore on Dyno Exit** (`ultra_drive_modes.h`): Added toggleable Slip Start traction mode and explicit 3-second `NORMAL` restoration burst when exiting Dyno/Drift mode so ESP recovers cleanly.

---

## `v3.42.0-Ultra` — 2026-12-07

### 中文
- **防重启双保险强化**：增强 `0x331` 连续补发与双回显机制。
- **设置菜单召唤状态实时同步**：修复菜单列表上无限距离召唤开关状态显示滞后的问题。
- **真实 BODY `0x293` 越野/漂移与 `0x2B6` 实读反馈**：改用实车验证的 `0x293` 控制报文与 `0x2B6` 状态回读。
- **BODY 任务 10 ms 远光频闪**：将远光频闪迁移至 BODY 通道 10 ms 调度并保护计数器。

### English
- **Reinforced `0x331` Anti-Reboot**: Strengthened continuous `0x331` replay and double-echo handling.
- **Settings Summon Status Sync**: Fixed stale OFF/ON badge display for Summon Range Unlock on the Settings list.
- **Real BODY `0x293` Off-Road/Dyno & `0x2B6` Feedback**: Switched traction/dyno control to verified BODY `0x293` frames with live `0x2B6` readback.
- **10 ms BODY-Task High-Beam Strobe**: Moved strobe timing into the BODY task at 10 ms cadence with protected rolling counters.

---

## `v3.41.1-Ultra` — 2026-12-07

### 中文
- **实时功率条修复**（`ultra_battery_health.h` / `ultra_hud_drag.h`）：放宽 `0x132` 报文 DLC 条件为 `>= 4`，并允许在 `P4_BODY` 优先的前提下回退读取 `P4_PARTY`，彻底解决功率条恒为 `0` 的问题。

### English
- **Live Power Bar Fix** (`ultra_battery_health.h`, `ultra_hud_drag.h`): Relaxed `0x132` DLC check to `>= 4` and enabled `P4_PARTY` fallback with `P4_BODY` priority so the live charge/discharge power bar never sticks at `0`.

---

## `v3.41.0-Ultra` — 2026-12-07

### 中文
- **地板电 Kickdown 三档清晰模式**（`ultra_drive_modes.h` / 仪表盘）：将晦涩的提前触发参数升级为直觉化的 **柔和 / 均衡 / 激进** 三档模式，下方实时展示完整驾驶状态（舒适 / 运动 / 狂暴）。
- **HUD 同步驾驶模式显示**（`ultra_hud_drag.h`）：全屏 HUD 仪表同步显示当前「舒适 / 运动 / 狂暴」状态。

### English
- **Kickdown 3-Mode Presets** (`ultra_drive_modes.h`, dashboards): Replaced low-level threshold knobs with clear **Gentle / Balanced / Aggressive** presets and full live drive-mode status (Chill / Sport / Boost).
- **Cyber HUD Drive-Mode Indicator** (`ultra_hud_drag.h`): Added live Chill / Sport / Boost mode readout to the fullscreen HUD.

---

## `v3.40.1-Ultra` — 2026-12-07

### 中文
- **2021+/2022+ BMS 复用格式解码**（`ultra_battery_health.h`）：新增 `0x352` 与 `0x392` 复用帧解码，修正 `0x132` 电流正负号极性。
- **远光爆闪与 AP/召唤门控修正**（`ultra_strobe.h` / `ultra_drive_modes.h`）：修复爆闪滚码同步与拨杆长拉覆盖逻辑，并在 AP/召唤激活期间安全门控 `0x334`。

### English
- **2021+/2022+ Multiplexed BMS Decoding** (`ultra_battery_health.h`): Added muxed `0x352` and `0x392` BMS decoders and corrected `0x132` pack current polarity.
- **Strobe Counter & AP/Summon Gating Fixes** (`ultra_strobe.h`, `ultra_drive_modes.h`): Fixed strobe counter sync / held-stalk override and gated `0x334` during active AP or Summon.

---

## `v3.40.0-Ultra` — 2026-12-07

### 中文
- **全量 `Model3CAN.dbc` 实车逐字段校准**：针对实车测试反馈，全面校准车速（`0x257`）、BMS 电量/健康度/电压/电流/温度、左右转向灯状态、「左右眨眼」致谢、AP 自动雨刮抑制、Kickdown 地板电与无限召唤数据解析与发包字段。

### English
- **Full `Model3CAN.dbc` Real-Vehicle Calibration**: Audited and recalibrated signal bitfields and scaling across speed (`0x257`), BMS SOC/SoH/voltage/current/temperature, turn signal indicators, Wink Thank-You, AP Auto-Wiper Off, Kickdown, and Summon based on real-car testing.

---

## `v3.39.0-Ultra` — 2026-12-06

### 中文
- **全屏 OLED 副屏 HUD 仪表盘**（`ultra_hud_drag.h`）：横屏纯黑防眩光液晶仪表，5 Hz 显示车速、挡位、转向灯、充放电能量条、AP/NOA 光环与电芯温控，内置屏幕常亮 WakeLock 与一键「左右眨眼」。
- **0–100 弹射加速计时器（Dragy 平替）**（`ultra_hud_drag.h`）：基于 50 Hz `0x257` 车速与微秒定时器，自动测 `0–60` / `0–100` / `60–120 km/h` 与峰值功率，绘制 SVG 速度-时间曲线并保存历史最佳。
- **「左右眨眼」礼貌致谢（Wink Thank-You）**（`ultra_wink_wiper.h`）：支持 1–3 轮交替闪烁 `左→右→左→右` 与 450/650/850 ms 节奏可调。
- **AP 下强制关闭自动雨刮**（`ultra_wink_wiper.h`）：拦截 BODY `0x3E9` 雨刮指令，手按雨刮键自动让位 20 秒。

### English
- **Fullscreen OLED Cyber HUD** (`ultra_hud_drag.h`): Anti-glare landscape OLED dashboard running at 5 Hz with speed, gear, blinkers, charge/discharge bar, AP/NOA halo, battery telemetry, WakeLock, and one-tap Wink Thank-You.
- **0–100 km/h Drag Timer** (`ultra_hud_drag.h`): 50 Hz `0x257` speed + microsecond timer measuring `0–60`, `0–100`, and `60–120 km/h` plus peak kW/HP, live SVG speed curve, and NVS best-run tracking.
- **Left-Right Wink Thank-You** (`ultra_wink_wiper.h`): Alternating left/right turn-signal thank-you sequence (1–3 cycles, 450/650/850 ms cadence).
- **AP Auto-Wiper Off** (`ultra_wink_wiper.h`): Suppresses automatic dry-wiping on BODY `0x3E9` during Autopilot, yielding for 20 s on manual wiper press.

---

## `v3.38.0-Ultra` — 2026-12-06

### 中文
- **特斯拉极简双环电池健康看板（方案 A）**（`ultra_battery_health.h` / 仪表盘）：全新 SVG 双弧环设计直观呈现 SoH% 与 SOC%、双向充放电功率条、电芯温差与压差 ΔmV 双诊断卡。
- **专业版 Kickdown 地板电算法**（`ultra_drive_modes.h`）：引入油门深度 + 急踩速率（`dP/dt`）双条件触发、松油门防抖滞回保持及刹车/AP/非 D 挡瞬退安全互锁。
- **远光爆闪多触发模式**（`ultra_strobe.h`）：新增默认 **「短拉 + 长拉（松手即停）」** 模式，兼容「三连拉」与「仅网页手动」。

### English
- **Dual-Arc Battery Health Dashboard (Scheme A)** (`ultra_battery_health.h`, dashboards): Redesigned pure-readout BMS dashboard with dual SVG rings (SoH% & SOC%), bidirectional power bar, and cell delta-temp / delta-mV diagnostics.
- **Pro Kickdown Algorithm** (`ultra_drive_modes.h`): Dual-condition pedal depth + `dP/dt` stomp trigger with smooth release hysteresis and brake/AP/non-D safety interlocks.
- **Multi-Trigger High-Beam Strobe** (`ultra_strobe.h`): Added default **Short + Long Pull (hold-to-strobe)** mode alongside triple-pull and web-only triggers.

---

## `v3.37.0-Ultra` — 2026-12-06

### 中文
- **首批 Ultra 增强功能套件上线**：
  - 智能地板电 Kickdown（`ultra_drive_modes.h`）；
  - 纯只读 BMS 电池健康看板（`ultra_battery_health.h`）；
  - Wi-Fi 空闲定时节能休眠降温（`ultra_wifi_sleep.h`）；
  - 远光灯频闪 Strobe（`ultra_strobe.h`）；
  - 越野 / 关闭 ESP / 动力狂暴模式控制（`ultra_drive_modes.h`）；
  - 可视化中文 CAN 抓包分析器（`ultra_can_inspector.h`）：内置 35+ 特斯拉报文中文名、变化字节高亮、多 ID 过滤与 CSV 导出。

### English
- **Initial Ultra Feature Suite**:
  - Smart Kickdown (`ultra_drive_modes.h`);
  - Read-only BMS Battery SoH Dashboard (`ultra_battery_health.h`);
  - Idle Wi-Fi Sleep for thermal reduction (`ultra_wifi_sleep.h`);
  - High-Beam Strobe (`ultra_strobe.h`);
  - Off-Road / ESP-Off / Boost drive mode controls (`ultra_drive_modes.h`);
  - Visual Chinese CAN Inspector (`ultra_can_inspector.h`) with 35+ Tesla CAN frame names, changed-byte highlighting, multi-ID filtering, and CSV export.

---

## `v3.36.0-Ultra` — 2026-12-06

### 中文
- **`Tesla-P4CAN-Ultra` 正式立项与首次开源发布**（开发者：`lipanlp` / 品牌标识：**`Freedom404`**）：
  - 完成全仓库目录整理、版本号体系升级与中文仪表盘/离线演示页（`zh-CN/dashboard_demo.zh-CN.html`）`Freedom404` 标识集成；
  - 强化高优先级 `0x331` 上电免重启补发（修复 6 字节 NVS 持久化、开机抢发、两段式高频补发与独立网页开关）；
  - 集成无限距离召唤（`0x309 → 0x3DB` 57-bit 车辆坐标替换与 10 Hz 心跳补发，默认关闭、NVS 记忆）。

### English
- **Initial Open-Source Release of `Tesla-P4CAN-Ultra`** (Developer: `lipanlp` / Brand: **`Freedom404`**):
  - Reorganized repository structure, established `v3.36.0-Ultra` versioning, and integrated `Freedom404` branding across the Chinese dashboard and standalone demo (`zh-CN/dashboard_demo.zh-CN.html`);
  - Hardened high-priority `0x331` anti-reboot replay (fixed 6-byte NVS persistence, early boot priming, two-stage high-rate replay, and dedicated web toggle);
  - Integrated Summon Range Unlock (`0x309 → 0x3DB` 57-bit vehicle GPS substitution with 10 Hz heartbeat, default OFF, NVS persisted).
