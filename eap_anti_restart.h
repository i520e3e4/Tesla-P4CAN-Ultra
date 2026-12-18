#pragma once
// ─────────────────────────────────────────────────────────────
// EAP / TLSSC anti-restart — High-priority cached 0x331 replay
//
// Enhancements over upstream PR #15:
//   1) Fixed 6-byte (12 hex char) 0x331 NVS load bug (Tesla Model 3/Y
//      0x331 DLC is 6 bytes, not 8). Now supports DLC 1..8 cleanly.
//   2) Independent NVS-persisted toggle ("0x331 补发", key features/eapNrOn,
//      default ON) while still requiring "TLSSC Restore" as prerequisite.
//   3) Higher boot-up priority:
//        - eapNrBootPrime() fires immediately after CHASSIS CAN comes up
//          in setup(), BEFORE Wi-Fi/BLE/Web/other tasks start.
//        - eapNrTick() runs at the top of CAN-B service loop (right after
//          R79 checkpoint, ahead of preheat/window/continuous-AP/TSL9).
//        - Two-phase cadence: 20 Hz (50 ms) for first 5 s boot burst,
//          then 10 Hz (100 ms) for the rest of the 60 s window.
//        - Short 2 ms bounded barrier/TX wait so boot replay wins over
//          lower-priority traffic; ESP_ERR_TIMEOUT is counted as "busy"
//          (yield), not failure.
//   4) Rich live state & diagnostics for Web UI status display.
// ─────────────────────────────────────────────────────────────

#include <Arduino.h>

#define EAP_NR_NS             "features"
#define EAP_NR_KEY_ON         "eapNrOn"    // independent toggle (default true)
#define EAP_NR_KEY_FRAME      "eapFrame"   // cached 0x331 payload (2..16 hex chars)
#define EAP_NR_WINDOW_MS      60000u
#define EAP_NR_FAST_WINDOW_MS 5000u
#define EAP_NR_FAST_PERIOD_MS 50u          // 20 Hz during first 5 s
#define EAP_NR_PERIOD_MS      100u         // 10 Hz during 5..60 s
#define EAP_NR_MAX_FRAME      650u
#define EAP_NR_STOCK_FRESH_MS 2500u
#define EAP_NR_MCU_REBOOT_GAP_MS 6000u

static volatile bool     eapNrEnabled = true;
static uint8_t           eapNrFrame[8] = {};
static volatile uint8_t  eapNrFrameLen = 0;
static volatile bool     eapNrFrameValid = false;
static volatile bool     eapNrPersisted = false;
static volatile bool     eapNrPersistPending = false;
static volatile bool     eapNrBootPrimeOk = false;
static volatile uint32_t eapNrStockRx = 0;
static volatile uint32_t eapNrStockMs = 0;
static volatile uint32_t eapNrReplayOk = 0;
static volatile uint32_t eapNrReplayFail = 0;
static volatile uint32_t eapNrReplayBusy = 0;
static volatile uint32_t eapNrReplaySkip = 0;
static volatile uint32_t eapNrLastReplayMs = 0;
static volatile int16_t  eapNrLastErr = 0;
static volatile uint32_t eapNrArmedMs = 0;
static volatile uint16_t eapNrBurst = 0;

static void eapNrLoad() {
  Preferences p;
  if (!p.begin(EAP_NR_NS, true)) return;
  const bool on = p.getBool(EAP_NR_KEY_ON, true);
  const String hex = p.getString(EAP_NR_KEY_FRAME, "");
  p.end();
  portENTER_CRITICAL(&serviceSettingsMux);
  eapNrEnabled = on;
  portEXIT_CRITICAL(&serviceSettingsMux);
  const size_t hexLen = hex.length();
  if (hexLen < 2u || hexLen > 16u || (hexLen & 1u) != 0u) return;
  const uint8_t dlc = (uint8_t)(hexLen / 2u);
  auto nib = [](char c) -> int8_t {
    if (c >= '0' && c <= '9') return (int8_t)(c - '0');
    if (c >= 'a' && c <= 'f') return (int8_t)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return (int8_t)(c - 'A' + 10);
    return -1;
  };
  uint8_t tmp[8] = {};
  for (uint8_t i = 0; i < dlc; i++) {
    const int8_t a = nib(hex[i * 2]), b = nib(hex[i * 2 + 1]);
    if (a < 0 || b < 0) return;
    tmp[i] = (uint8_t)((a << 4) | b);
  }
  for (uint8_t i = 0; i < dlc; i++) eapNrFrame[i] = tmp[i];
  eapNrFrameLen = dlc;
  eapNrFrameValid = true;
  eapNrPersisted = true;  // already on disk: do not rewrite this power cycle
}

static bool ultraFastBootSave();

static void eapNrPersistFrame() {
  uint8_t frameCopy[8] = {};
  uint8_t len = 0;
  bool valid = false;
  portENTER_CRITICAL(&serviceSettingsMux);
  const bool alreadyPersisted = eapNrPersisted;
  valid = eapNrFrameValid;
  len = eapNrFrameLen;
  if (valid && len >= 1u && len <= 8u) memcpy(frameCopy, eapNrFrame, len);
  portEXIT_CRITICAL(&serviceSettingsMux);
  if (alreadyPersisted || !valid || len < 1u || len > 8u) return;
  char hex[17];
  for (uint8_t i = 0; i < len; i++)
    snprintf(hex + i * 2, 3, "%02X", frameCopy[i]);
  hex[len * 2] = '\0';
  Preferences p;
  if (!p.begin(EAP_NR_NS, false)) return;
  const size_t n = p.putString(EAP_NR_KEY_FRAME, hex);
  p.end();
  if (n > 0) {
    portENTER_CRITICAL(&serviceSettingsMux);
    // Only mark persisted if eapNrFrame did not change concurrently while writing NVS.
    if (eapNrFrameValid && eapNrFrameLen == len && memcmp(eapNrFrame, frameCopy, len) == 0) {
      eapNrPersisted = true;
      eapNrPersistPending = false;
    }
    portEXIT_CRITICAL(&serviceSettingsMux);
    (void)ultraFastBootSave();
  }
}

static void eapNrReapplyModeOnModeChange(uint8_t mode) {
  bool needPersist = false;
  portENTER_CRITICAL(&serviceSettingsMux);
  if (chinaRestoreLastRawValid && chinaRestoreLastDlc >= 1u && chinaRestoreLastDlc <= 8u) {
    memcpy(eapNrFrame, chinaRestoreLastRaw, chinaRestoreLastDlc);
    eapNrFrame[0] = chinaRestorePatchByte0(chinaRestoreLastRaw[0], mode);
    eapNrFrameLen = chinaRestoreLastDlc;
    eapNrFrameValid = true;
    eapNrPersisted = false;
    eapNrPersistPending = true;
    needPersist = true;
  } else if (eapNrFrameValid && eapNrFrameLen >= 1u && eapNrFrameLen <= 8u) {
    eapNrFrame[0] = chinaRestorePatchByte0(eapNrFrame[0], mode);
    eapNrPersisted = false;
    eapNrPersistPending = true;
    needPersist = true;
  }
  portEXIT_CRITICAL(&serviceSettingsMux);
  if (needPersist) eapNrPersistFrame();
}

static void eapNrServicePersistInLoop() {
  if (eapNrPersistPending && !eapNrPersisted) {
    eapNrPersistFrame();
  }
}

static bool eapNrSetEnabled(bool on) {
  if (!canTxBarrierMutex || xSemaphoreTake(canTxBarrierMutex, pdMS_TO_TICKS(100)) != pdTRUE)
    return false;
  Preferences p;
  bool saved = false;
  if (p.begin(EAP_NR_NS, false)) {
    saved = p.putBool(EAP_NR_KEY_ON, on) == sizeof(bool);
    p.end();
  }
  if (saved) {
    portENTER_CRITICAL(&serviceSettingsMux);
    eapNrEnabled = on;
    portEXIT_CRITICAL(&serviceSettingsMux);
    if (on) {
      if (eapNrFrameValid && !eapNrPersisted) eapNrPersistFrame();
      eapNrArmedMs = 0;
      eapNrBurst = 0;
      eapNrStockMs = 0;
      eapNrLastReplayMs = 0;
    }
  }
  xSemaphoreGive(canTxBarrierMutex);
  if (saved) (void)ultraFastBootSave();
  return saved;
}

static esp_err_t eapNrTransmitChassisDirect(TickType_t txWait) {
  uint8_t frameCopy[8] = {};
  uint8_t len = 0;
  bool valid = false;
  portENTER_CRITICAL(&serviceSettingsMux);
  valid = eapNrFrameValid;
  len = eapNrFrameLen;
  if (valid && len >= 1u && len <= 8u) memcpy(frameCopy, eapNrFrame, len);
  portEXIT_CRITICAL(&serviceSettingsMux);
  if (!p4CanHandles[P4_CHASSIS] || !p4CanOnline[P4_CHASSIS] ||
      !valid || len < 1u || len > 8u) {
    return ESP_ERR_INVALID_STATE;
  }
  twai_message_t f = {};
  f.identifier = 0x331u;
  f.extd = 0;
  f.rtr = 0;
  f.data_length_code = len;
  for (uint8_t i = 0; i < len; i++) f.data[i] = frameCopy[i];
  const esp_err_t err = twai_transmit_v2(p4CanHandles[P4_CHASSIS], &f, txWait);
  if (err == ESP_OK) __atomic_add_fetch(&p4CanTxAccepted[P4_CHASSIS], 1U, __ATOMIC_RELAXED);
  else __atomic_add_fetch(&p4CanTxRejected[P4_CHASSIS], 1U, __ATOMIC_RELAXED);
  return err;
}

// Earliest boot-time prime: called right after p4CanInstall() in setup(),
// before CAN tasks, Wi-Fi, BLE, or WebServer start, to beat MCU boot latch.
static void eapNrBootPrime() {
  portENTER_CRITICAL(&serviceSettingsMux);
  const bool active = chinaRestoreEnabled && eapNrEnabled;
  portEXIT_CRITICAL(&serviceSettingsMux);
  if (!active || !eapNrFrameValid || canUsbPassive() || canTxAdministrativeHold) return;
  if (!p4CanHandles[P4_CHASSIS] || !p4CanOnline[P4_CHASSIS]) return;

  const uint32_t now = (uint32_t)millis();
  if (eapNrArmedMs == 0) eapNrArmedMs = now ? now : 1u;
  const esp_err_t err = eapNrTransmitChassisDirect(pdMS_TO_TICKS(5));
  eapNrLastErr = (int16_t)err;
  if (err == ESP_OK) {
    eapNrBootPrimeOk = true;
    eapNrReplayOk++;
    eapNrBurst++;
    eapNrLastReplayMs = now ? now : 1u;
  } else if (err == ESP_ERR_TIMEOUT) {
    eapNrReplayBusy++;
  } else {
    eapNrReplayFail++;
  }
}

// Called next to chinaRestoreEcho() for every stock 0x331, on both CAN paths.
static void eapNrObserve331(uint8_t bus, uint32_t id, uint8_t dlc,
                            const uint8_t *data, uint32_t ms) {
  if (bus != P4_CHASSIS || id != 0x331u || dlc < 1 || dlc > 8 || !data) return;
  eapNrStockRx++;
  eapNrStockMs = ms ? ms : 1u;
  uint8_t patched[8] = {};
  for (uint8_t i = 0; i < dlc; i++) patched[i] = data[i];
  portENTER_CRITICAL(&serviceSettingsMux);
  const uint8_t mode = chinaRestoreMode;
  const bool persist = chinaRestoreEnabled && eapNrEnabled;
  patched[0] = chinaRestorePatchByte0(data[0], mode);
  bool changed = (eapNrFrameLen != dlc) || !eapNrFrameValid;
  for (uint8_t i = 0; i < dlc && !changed; i++)
    if (eapNrFrame[i] != patched[i]) changed = true;
  if (changed) {
    for (uint8_t i = 0; i < dlc; i++) eapNrFrame[i] = patched[i];
    eapNrFrameLen = dlc;
    eapNrFrameValid = true;
    // Defer NVS flash write out of the Core 1 CAN RX hot path to prevent cache stalls.
    if (persist) {
      eapNrPersisted = false;
      eapNrPersistPending = true;
    }
  }
  portEXIT_CRITICAL(&serviceSettingsMux);
}

// High-priority continuous replay tick: called at the top of CAN-B service loop.
//   - Boot-prime window (first 60 s after boot or mid-session MCU restart):
//     20 Hz (50 ms) for first 5 s, then 10 Hz (100 ms) while vehicle is awake.
//   - Active vehicle suppression (whenever stock 0x331 was observed within 2.5 s):
//     20 Hz (50 ms) in P-gear, 10 Hz (100 ms) in D/R — eliminates 1 Hz flip-flop
//     between stock 0x331 and patched byte0 that triggers P-gear MCU reboots.
//   - Vehicle sleep safety (X170 constant power): stops TX cleanly once stock 0x331
//     and CHASSIS CAN go silent, avoiding ACK-less BUS_OFF or vampire drain.
static void eapNrTick() {
  portENTER_CRITICAL(&serviceSettingsMux);
  const bool active = chinaRestoreEnabled && eapNrEnabled;
  portEXIT_CRITICAL(&serviceSettingsMux);
  if (!active) return;

  const uint32_t now = (uint32_t)millis();
  const uint32_t stockMs = eapNrStockMs;
  const bool stockActive = (stockMs != 0u) &&
      ((uint32_t)(now - stockMs) <= EAP_NR_STOCK_FRESH_MS);
  const uint32_t chLast = p4CanLastRxMs[P4_CHASSIS];
  const bool chassisAlive = (chLast != 0u) &&
      ((uint32_t)(now - chLast) <= EAP_NR_STOCK_FRESH_MS);

  // If CHASSIS bus is alive but stock 0x331 went silent for >= 6 s (e.g. MCU
  // restarted mid-session while car stayed awake), re-arm boot burst window.
  if (chassisAlive && !stockActive && stockMs != 0u &&
      (uint32_t)(now - stockMs) >= EAP_NR_MCU_REBOOT_GAP_MS) {
    eapNrArmedMs = now ? now : 1u;
    eapNrStockMs = 0u;
  }

  const uint32_t elapsed = eapNrArmedMs ? (uint32_t)(now - eapNrArmedMs) : 0u;
  const bool bootWindow = (eapNrArmedMs == 0u) || (elapsed < EAP_NR_WINDOW_MS);
  const bool shouldTransmit = stockActive || (bootWindow && (chassisAlive || !recoverySleeping));
  if (!shouldTransmit) return;

  const bool parkedFast = gateParked;
  const uint32_t periodMs = (elapsed < EAP_NR_FAST_WINDOW_MS || parkedFast)
      ? EAP_NR_FAST_PERIOD_MS : EAP_NR_PERIOD_MS;
  if (eapNrLastReplayMs && (uint32_t)(now - eapNrLastReplayMs) < periodMs) return;

  if (!canTxBarrierMutex || xSemaphoreTake(canTxBarrierMutex, pdMS_TO_TICKS(2)) != pdTRUE) {
    eapNrReplayBusy++;   // another injector holds the barrier; yield, retry next tick
    return;
  }
  do {
    if (canTxAdministrativeHold || canUsbPassive() ||
        !p4CanOnline[P4_CHASSIS] || !p4CanHandles[P4_CHASSIS] ||
        canTxBarrierState.epoch == 0u) break;
    if (p4CanBusB() == P4_CHASSIS && !twaiNonSummonAdmissionOpen()) break;
    if (eapNrArmedMs == 0u) eapNrArmedMs = now ? now : 1u;
    if (!eapNrFrameValid) { eapNrReplaySkip++; break; }

    const esp_err_t err = eapNrTransmitChassisDirect(pdMS_TO_TICKS(2));
    eapNrLastErr = (int16_t)err;
    if (err == ESP_ERR_TIMEOUT) { eapNrReplayBusy++; break; }
    eapNrLastReplayMs = now ? now : 1u;
    if (eapNrBurst < 65535u) eapNrBurst++;
    if (err == ESP_OK) eapNrReplayOk++; else eapNrReplayFail++;
  } while (0);
  xSemaphoreGive(canTxBarrierMutex);
}

static void eapNrStatsAppend(String &json) {
  uint8_t frameCopy[8] = {};
  uint8_t frameLen = 0;
  bool frameValid = false;
  portENTER_CRITICAL(&serviceSettingsMux);
  const bool on = eapNrEnabled;
  const bool prereq = chinaRestoreEnabled;
  frameValid = eapNrFrameValid;
  frameLen = eapNrFrameLen;
  if (frameValid && frameLen >= 1u && frameLen <= 8u) memcpy(frameCopy, eapNrFrame, frameLen);
  portEXIT_CRITICAL(&serviceSettingsMux);
  const uint32_t now = (uint32_t)millis();
  const bool stockFresh = eapNrStockMs != 0 &&
      (uint32_t)(now - eapNrStockMs) <= EAP_NR_STOCK_FRESH_MS;
  const uint32_t elapsed = eapNrArmedMs ? (uint32_t)(now - eapNrArmedMs) : 0u;
  const bool bootWindow = (eapNrArmedMs == 0u) || (elapsed < EAP_NR_WINDOW_MS);
  const uint32_t chLast = p4CanLastRxMs[P4_CHASSIS];
  const bool chassisAlive = (chLast != 0u) && ((uint32_t)(now - chLast) <= EAP_NR_STOCK_FRESH_MS);
  const bool windowActive = stockFresh || (bootWindow && (chassisAlive || !recoverySleeping));

  const char *state = "off";
  if (!on) state = "off";
  else if (!prereq) state = "prereq";
  else if (!frameValid) state = "wait_first";
  else if (!windowActive) state = "done";
  else state = "replaying";

  json += ",\"eap\":{\"enabled\":";
  json += on ? "true" : "false";
  json += ",\"prereq\":";
  json += prereq ? "true" : "false";
  json += ",\"state\":\""; json += state;
  json += "\",\"cacheValid\":";
  json += frameValid ? "true" : "false";
  json += ",\"cacheLen\":"; json += String((unsigned)frameLen);
  json += ",\"cacheHex\":\"";
  if (frameValid && frameLen <= 8u) {
    for (uint8_t i = 0; i < frameLen; i++) {
      char b[3]; snprintf(b, sizeof(b), "%02X", frameCopy[i]); json += b;
    }
  }
  json += "\",\"stockRx\":"; json += String((unsigned long)eapNrStockRx);
  json += ",\"stockFresh\":"; json += stockFresh ? "true" : "false";
  json += ",\"bootPrimeOk\":"; json += eapNrBootPrimeOk ? "true" : "false";
  json += ",\"windowActive\":"; json += windowActive ? "true" : "false";
  json += ",\"replayOk\":"; json += String((unsigned long)eapNrReplayOk);
  json += ",\"replayFail\":"; json += String((unsigned long)eapNrReplayFail);
  json += ",\"replayBusy\":"; json += String((unsigned long)eapNrReplayBusy);
  json += ",\"replaySkip\":"; json += String((unsigned long)eapNrReplaySkip);
  json += ",\"burst\":"; json += String((unsigned)eapNrBurst);
  json += ",\"lastErr\":"; json += String((int)eapNrLastErr);
  json += ",\"lastErrName\":\"";
  switch ((uint16_t)eapNrLastErr) {
    case 0: json += "OK"; break;
    case 0x107: json += "TX-busy"; break;
    case 0x103: json += "gate-closed"; break;
    case 0x10B: json += "send-failed"; break;
    default: json += "other"; break;
  }
  json += "\",\"epoch\":\""; json += canTxEpochSnapshot() ? "live" : "boot";
  json += "\"}";
}
