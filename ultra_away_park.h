#pragma once
// ─────────────────────────────────────────────────────────────
// Tesla-P4CAN-Ultra — Walk-Away Autopark (Experimental, Closed-Course Only)
//
// Session authorization uses fresh telemetry, never the compatibility PARK flag.
// ARMED is passive. Transport admission alone does not confirm vehicle movement.

#include <Arduino.h>

enum UapPhase : uint8_t {
  UAP_IDLE     = 0u,
  UAP_ARMED    = 1u,
  UAP_BEGIN    = 2u,
  UAP_PARKING  = 3u,
  UAP_ABORTING = 4u,
  UAP_DONE     = 5u,
  UAP_FAULT    = 6u
};

enum UapReason : uint8_t {
  UAP_REASON_NONE        = 0u,
  UAP_REASON_ARMED       = 1u,
  UAP_REASON_RUNNING     = 2u,
  UAP_REASON_DONE        = 3u,
  UAP_REASON_ABORTED     = 4u,
  UAP_REASON_TIMEOUT     = 5u,
  UAP_REASON_STOCK_LOST  = 6u,
  UAP_REASON_TX_STALL    = 7u,
  UAP_REASON_DRIVE_MODE  = 8u,
  UAP_REASON_FEEDBACK = 9u, UAP_REASON_PENDING = 10u,
  UAP_REASON_STOP_PENDING=11u, UAP_REASON_STOP_FAILED=12u,
  UAP_REASON_PARK_CONFIRM=13u, UAP_REASON_WAIT_BRAKE=14u
};

static constexpr uint8_t  UAP_REQ_NONE             = 0u;
static constexpr uint8_t  UAP_REQ_BEGIN            = 12u;
static constexpr uint8_t  UAP_REQ_ABORT            = 7u;

static constexpr uint32_t UAP_STOCK_FRESH_MS       = 600u;
static constexpr uint32_t UAP_DAS_FRESH_MS         = 1000u;
static constexpr uint32_t UAP_SLOT_FRESH_MS        = 1500u;
static constexpr uint32_t UAP_SIM_FRESH_MS         = 2500u;
static constexpr uint32_t UAP_RESEND_293_MS        = 25u;
static constexpr uint32_t UAP_TX_STALL_MS          = 1800u;
static constexpr uint32_t UAP_ARM_WINDOW_MS        = 30000u;
static constexpr uint32_t UAP_RUN_TIMEOUT_MS       = 120000u;
static constexpr uint32_t UAP_ENABLE_TIMEOUT_MS    = 120000u;
static constexpr uint32_t UAP_ABORT_HOLD_MS        = 1000u;
static constexpr uint32_t UAP_FAULT_RECOVER_MS     = 3000u;
static constexpr uint32_t UAP_DONE_DISARM_MS       = 1500u;

struct UapFrameCache {
  bool     valid;
  uint8_t  bus;
  uint8_t  dlc;
  uint32_t ms;
  uint8_t  data[8];
};

static portMUX_TYPE &uApMux = ultraDrvMux;
static uint32_t uApLastAcceptedMs=0, uApStartedMs=0;
static bool uApMotionSeen=false;
static uint32_t uApMotionStartMs=0;
static uint8_t uApMotionGear=0;
static bool uApSawDriveGear=false;
static uint8_t uApSelectedSlot=0xff;
static bool uApAbortAccepted=false;
static bool uApMayHaveStarted=false;

static volatile bool     uApEnabled          = false;
static volatile uint32_t uApEnabledAtMs      = 0u;
static volatile uint8_t  uApPhase            = UAP_IDLE;
static volatile uint8_t  uApRequest          = UAP_REQ_NONE;
static volatile uint8_t  uApLastReason       = UAP_REASON_NONE;
static volatile uint8_t  uApActiveDir        = 0u; // 1..4 if detected, else 0 -> sends 12
static volatile uint32_t uApSession          = 0u;
static volatile uint32_t uApArmMs            = 0u;
static volatile uint32_t uApPhaseMs          = 0u;
static volatile uint32_t uApDeadlineMs       = 0u;
static volatile uint32_t uApAbortUntilMs     = 0u;
static volatile uint32_t uApLastTxMs         = 0u;
static volatile uint32_t uApSessionTxOk      = 0u;
static volatile uint32_t uApTxOk             = 0u;
static volatile uint32_t uApTxFail           = 0u;
static volatile uint32_t uApSimTxOk          = 0u;
static volatile uint32_t uApSimTxFail        = 0u;
static volatile uint32_t uApRestoreCount     = 0u;
static volatile int32_t  uApLastErr          = 0;

// Release means ceasing overrides. Never replay old door or seat data.
static uint32_t uApEpoch=0;
static volatile uint32_t uApParkConfirmMs    = 0u;

// Observed telemetry
static volatile bool     uApDasReady         = false;
static volatile bool     uApDasParked        = false;
static volatile bool     uApDasWaitBrake     = false;
static volatile uint32_t uApDasMs            = 0u;

static volatile uint8_t  uApSlotType         = 0xFFu; // 0..3
static volatile uint32_t uApSlotMs           = 0u;
static volatile uint32_t uApSlotRx           = 0u;

// Per-ID latest real stock frames (never overwritten by our own echoes)
static UapFrameCache uApStock293[P4_CAN_COUNT] = {};
static UapFrameCache uApStock30a               = {};
static UapFrameCache uApStock3a1[P4_CAN_COUNT] = {};
static UapFrameCache uApStock3c2               = {};
static UapFrameCache uApStock102               = {};
static UapFrameCache uApStock2e1               = {};

// ─── Pure Checksum & Field Helpers ───────────────────────────

static inline uint8_t uApChecksum30a(const uint8_t *d, uint8_t dlc) {
  uint16_t s = 0x0Du; // (0x30A & 0xFF) + (0x30A >> 8)
  const uint8_t n = (dlc == 4u) ? 3u : 7u;
  for (uint8_t i = 0; i < n; ++i) s += d[i];
  return (uint8_t)s;
}

static inline uint8_t uApChecksum3a1(const uint8_t *d) {
  uint16_t s = 0xC0u;
  for (uint8_t i = 0; i < 7u; ++i) s += d[i];
  return (uint8_t)s;
}

static inline bool uApPatch293(uint8_t *d, uint8_t dlc, uint8_t req, uint8_t dir) {
  if (!d || dlc < 8u) return false;
  uint8_t code = 0u;
  if (req == UAP_REQ_BEGIN) {
    code = (dir >= 1u && dir <= 4u) ? dir : UAP_REQ_BEGIN;
  } else if (req == UAP_REQ_ABORT) {
    code = UAP_REQ_ABORT;
  } else {
    return false;
  }
  d[3] = (uint8_t)((d[3] & 0x0Fu) | ((code & 0x0Fu) << 4));
  const uint8_t ctr = (uint8_t)(((d[6] >> 4) + 1u) & 0x0Fu);
  d[6] = (uint8_t)((d[6] & 0x0Fu) | (ctr << 4));
  d[7] = teslaAdditiveChecksumPure(0x293u, d);
  return true;
}

static inline bool uApPatch30a(uint8_t *d, uint8_t dlc, bool bumpCtr) {
  if (!d || (dlc != 4u && dlc != 8u)) return false;
  const uint8_t ckIdx = (dlc == 4u) ? 3u : 7u;
  if (uApChecksum30a(d, dlc) != d[ckIdx]) return false;
  const uint8_t before0 = d[0];
  d[0] = (uint8_t)((d[0] & 0xF8u) | 0x01u); // seat occupancy = 1 (occupied)
  d[0] = (uint8_t)((d[0] & 0xE7u) | 0x08u); // driver buckle = 1 (buckled)
  if (d[0] == before0) return false;        // already seated & buckled -> no echo needed
  if (bumpCtr) {
    const uint8_t ctrIdx = (dlc == 4u) ? 2u : 6u;
    const uint8_t ctr = (uint8_t)(((d[ctrIdx] >> 4) + 1u) & 0x0Fu);
    d[ctrIdx] = (uint8_t)((d[ctrIdx] & 0x0Fu) | (ctr << 4));
  }
  d[ckIdx] = uApChecksum30a(d, dlc);
  return true;
}

static inline bool uApPatch3a1(uint8_t *d, uint8_t dlc, bool bumpCtr) {
  if (!d || dlc != 8u || (d[6] & 0x0Fu) != 2u) return false;
  if (uApChecksum3a1(d) != d[7]) return false;
  uint8_t before[8];
  memcpy(before, d, 8u);
  d[0] |= 0x80u;
  d[1] &= (uint8_t)~0x20u;
  d[3] = (uint8_t)((d[3] | 0xC0u) & (uint8_t)~0x10u);
  d[4] &= (uint8_t)~0x03u;
  if (memcmp(before, d, 8u) == 0) return false;
  if (bumpCtr) {
    const uint8_t ctr = (uint8_t)(((d[6] >> 4) + 1u) & 0x0Fu);
    d[6] = (uint8_t)((d[6] & 0x0Fu) | (ctr << 4));
  }
  d[7] = uApChecksum3a1(d);
  return true;
}

// 0x3C2 mux0: byte6 bit0-1 frontBuckleSwitch (2=ON), bit2-3 frontOccupancySwitch (2=ON -> 0x08)
static inline bool uApPatch3c2(uint8_t *d, uint8_t dlc) {
  if (!d || dlc != 8u || (d[0] & 0x03u) != 0u) return false;
  const uint8_t next6 = (uint8_t)((d[6] & 0xF0u) | 0x0Au);
  if (d[6] == next6) return false;
  d[6] = next6;
  return true;
}

// 0x102 VCLEFT_doorStatus: byte0 low nibble = frontLatchStatus (2 = CLOSED)
static inline bool uApPatch102(uint8_t *d, uint8_t dlc) {
  if (!d || dlc != 8u) return false;
  const uint8_t next0 = (uint8_t)((d[0] & 0xF0u) | 0x02u);
  if (d[0] == next0) return false;
  d[0] = next0;
  return true;
}

// 0x2E1 VCFRONT_status mux0: byte6 bit1=anyClosureOpen, bit2=anyDoorOpen -> clear
static inline bool uApPatch2e1(uint8_t *d, uint8_t dlc) {
  if (!d || dlc != 8u || (d[0] & 0x07u) != 0u) return false;
  if ((d[6] & 0x06u) == 0u) return false;
  d[6] &= (uint8_t)~0x06u;
  return true;
}

static bool ultraAwayParkBusyLocked() {
  return uApPhase==UAP_ABORTING || (uApEnabled && (uApPhase==UAP_ARMED ||
      uApPhase==UAP_BEGIN || uApPhase==UAP_PARKING));
}
static bool uApModeConflictLocked() {
  return uSlipStartOn || uOffroadOn || uEspOffOn || uBoostOn || uKdActive;
}
static bool uApFeedbackLocked(uint32_t now) {
  return uApDasMs && (uint32_t)(now-uApDasMs)<=UAP_DAS_FRESH_MS &&
      ultraDriveInputsFreshLocked(now) && !uApModeConflictLocked();
}
static bool uApAny293FreshLocked(uint32_t now, uint32_t maxAgeMs);

static bool uApReadyLocked(uint32_t now) {
  return uApFeedbackLocked(now) && uApDasReady && !uApDasWaitBrake && !uApDasParked &&
      uKdStopped && (uKdGear==1 || uKdGear==2 || uKdGear==4) && uApSlotMs &&
      (uint32_t)(now-uApSlotMs)<=UAP_SLOT_FRESH_MS;
}
static bool uApRunningLocked(uint32_t now) {
  return uApEnabled && uApPhase==UAP_PARKING && uApRequest==UAP_REQ_BEGIN && uApMotionSeen &&
      uApFeedbackLocked(now) && uApDasReady && !uApDasWaitBrake && !uApDasParked &&
      (uKdGear==2 || uKdGear==4) && uApSessionTxOk &&
      (int32_t)(now-uApDeadlineMs)<0 &&
      (uint32_t)(now-uApLastAcceptedMs)<UAP_TX_STALL_MS &&
      uApAny293FreshLocked(now,UAP_STOCK_FRESH_MS);
}
static inline bool uApSimActiveLocked() {
  return uApRunningLocked(millis());
}

static inline bool ultraAwayParkIsActive() {
  portENTER_CRITICAL(&uApMux);
  const bool a = ultraAwayParkBusyLocked();
  portEXIT_CRITICAL(&uApMux);
  return a;
}

// Safe single-frame transmit helper: NEVER calls canTxEpochSnapshot() inside lock!
static esp_err_t uApSendFrameSafe(uint8_t bus, uint32_t id, uint8_t dlc,
                                  const uint8_t *data, uint32_t session, uint8_t request=UAP_REQ_NONE) {
  if (bus >= P4_CAN_COUNT || dlc < 1u || dlc > 8u || !data || id == 0x331u) {
    return ESP_ERR_INVALID_ARG;
  }
  if (!canTxBarrierMutex || xSemaphoreTake(canTxBarrierMutex, 0) != pdTRUE) {
    return ESP_ERR_TIMEOUT;
  }
  esp_err_t err = ESP_ERR_INVALID_STATE;
  const uint32_t now=millis();
  portENTER_CRITICAL(&uApMux);
  const bool current=session==uApSession && uApEpoch==canTxBarrierState.epoch;
  const bool aborting = uApPhase==UAP_ABORTING && !uApAbortAccepted &&
      (int32_t)(now-uApAbortUntilMs)<0;
  const bool start = uApEnabled && uApPhase==UAP_BEGIN && uApReadyLocked(now) &&
      uApSelectedSlot==uApSlotType && !(uApSawDriveGear && uKdGear==1) &&
      (int32_t)(now-uApDeadlineMs)<0 &&
      (uint32_t)(now-(uApSessionTxOk?uApLastAcceptedMs:uApStartedMs))<UAP_TX_STALL_MS;
  const bool freshControl=uApStock293[bus].valid &&
      (uint32_t)(now-uApStock293[bus].ms)<=UAP_STOCK_FRESH_MS;
  const bool authorized=current && (id!=0x293u ? uApRunningLocked(now) :
      freshControl && request==uApRequest && (request==UAP_REQ_ABORT ? aborting :
          request==UAP_REQ_BEGIN && (start || uApRunningLocked(now))));
  // Cancellation must include a request already past the last admission check.
  if (authorized && request==UAP_REQ_BEGIN) uApMayHaveStarted=true;
  portEXIT_CRITICAL(&uApMux);
  if (authorized && !canTxAdministrativeHold && !canUsbPassive() && p4CanAllRunning() &&
      canTxBarrierState.epoch != 0u &&
      (bus != p4CanBusB() || twaiNonSummonAdmissionOpen())) {
    CanFrame out = {};
    out.bus = bus;
    out.can_id = id;
    out.can_dlc = dlc;
    memcpy(out.data, data, dlc);
    err = p4CanSendFrame(&out);
  }
  if (authorized && request==UAP_REQ_BEGIN) {
    portENTER_CRITICAL(&uApMux);
    if (session==uApSession && err!=ESP_OK && !uApSessionTxOk) uApMayHaveStarted=false;
    portEXIT_CRITICAL(&uApMux);
  }
  xSemaphoreGive(canTxBarrierMutex);
  return err;
}

// Picks the freshest cached stock 0x293 across all physical buses.
static bool uApFresh293Locked(uint32_t now, uint8_t dataOut[8], uint8_t &busOut) {
  int best = -1;
  uint32_t bestMs = 0u;
  for (uint8_t b = 0; b < P4_CAN_COUNT; ++b) {
    const UapFrameCache &c = uApStock293[b];
    if (!c.valid || c.dlc < 8u || c.ms == 0u) continue;
    if ((uint32_t)(now - c.ms) > UAP_STOCK_FRESH_MS) continue;
    if (best < 0 || (int32_t)(c.ms - bestMs) > 0) {
      best = (int)b;
      bestMs = c.ms;
    }
  }
  if (best < 0) return false;
  memcpy(dataOut, uApStock293[best].data, 8u);
  busOut = (uint8_t)best;
  return true;
}

static bool uApAny293FreshLocked(uint32_t now, uint32_t maxAgeMs) {
  for (uint8_t b = 0; b < P4_CAN_COUNT; ++b) {
    const UapFrameCache &c = uApStock293[b];
    if (c.valid && c.dlc >= 8u && c.ms != 0u && (uint32_t)(now - c.ms) <= maxAgeMs) {
      return true;
    }
  }
  return false;
}

static bool uApSend293Now(uint8_t bus, const uint8_t stock[8], uint8_t req,
                          uint8_t dir, uint32_t now, uint32_t session) {
  uint8_t payload[8];
  memcpy(payload, stock, 8u);
  if (!uApPatch293(payload, 8u, req, dir)) return false;
  const esp_err_t err = uApSendFrameSafe(bus, 0x293u, 8u, payload, session,req);
  portENTER_CRITICAL(&uApMux);
  const bool ok=err==ESP_OK;
  if (ok) ++uApTxOk; else ++uApTxFail;
  if (session==uApSession && req==uApRequest) {
    uApLastTxMs=now ? now : 1u;
    uApLastErr=err;
    if (req==UAP_REQ_ABORT && ok) {
      uApAbortAccepted=true;
      uApMayHaveStarted=false;
      uApPhase=UAP_IDLE;
      uApRequest=UAP_REQ_NONE;
      uApLastReason=UAP_REASON_ABORTED;
    } else if (req==UAP_REQ_BEGIN && ok) {
      ++uApSessionTxOk;
      uApLastAcceptedMs=now;
    }
  }
  portEXIT_CRITICAL(&uApMux);
  return ok;
}

// ─── CAN RX Observer (called from CAN A, CAN B, and Extra bus paths) ──

static void ultraAwayParkObserve(uint8_t bus, uint32_t id, uint8_t dlc,
                                 const uint8_t *data, uint32_t ms) {
  if (!data || bus >= P4_CAN_COUNT || dlc < 4u || dlc > 8u) return;
  const uint32_t stamp = ms ? ms : 1u;
  uint32_t session=0;

  // 1. 0x399 / 0x39B DAS_status: ready / parked / waitBrake feedback
  if ((id == 0x399u || id == 0x39Bu) && dlc >= 6u) {
    portENTER_CRITICAL(&uApMux);
    uApDasReady     = (data[3] & 0x01u) != 0u;
    uApDasParked    = (data[3] & 0x02u) != 0u;
    uApDasWaitBrake = (data[3] & 0x04u) != 0u;
    uApDasMs        = stamp;
    portEXIT_CRITICAL(&uApMux);
    return;
  }

  // 2. 0x24E PARK_pscVehSlot: read-only target slot type
  if (id == 0x24Eu && dlc == 8u) {
    const uint8_t sx = data[6], sy = data[7];
    const bool valid = (sx > 0u && sy > 0u && sx < 0xFEu && sy < 0xFEu);
    portENTER_CRITICAL(&uApMux);
    uApSlotRx++;
    if (valid) {
      uApSlotType = (uint8_t)(data[0] & 0x03u);
      uApSlotMs = stamp;
    } else { uApSlotMs=0; uApSlotType=0xff; }
    portEXIT_CRITICAL(&uApMux);
    return;
  }

  // 3. 0x293 UI_chassisControl: cache stock & immediately echo request when active
  if (id == 0x293u && dlc == 8u) {
    if (data[7] != teslaAdditiveChecksumPure(0x293u, data)) return;
    bool echoNow = false;
    uint8_t req = UAP_REQ_NONE, dir = 0u;
    portENTER_CRITICAL(&uApMux);
    UapFrameCache &c = uApStock293[bus];
    c.valid = true; c.bus = bus; c.dlc = 8u; c.ms = stamp;
    memcpy(c.data, data, 8u);
    if (uApEnabled && uApRequest != UAP_REQ_NONE &&
        (uApPhase == UAP_BEGIN || uApPhase == UAP_PARKING || uApPhase == UAP_ABORTING)) {
      session=uApSession;
      echoNow = true;
      req = uApRequest;
      dir = uApActiveDir;
    }
    portEXIT_CRITICAL(&uApMux);
    if (echoNow) uApSend293Now(bus, data, req, dir, stamp,session);
    return;
  }

  // 4. Simulation frames (cache real stock always; echo patched ONLY while uApSimActive)
  if (id == 0x30Au && (dlc == 4u || dlc == 8u)) {
    const uint8_t ckIdx = (dlc == 4u) ? 3u : 7u;
    if (uApChecksum30a(data, dlc) != data[ckIdx]) return;
    bool simOn = false;
    portENTER_CRITICAL(&uApMux);
    uApStock30a.valid = true; uApStock30a.bus = bus; uApStock30a.dlc = dlc; uApStock30a.ms = stamp;
    memcpy(uApStock30a.data, data, dlc);
    session=uApSession;
    simOn = uApSimActiveLocked();
    portEXIT_CRITICAL(&uApMux);
    if (simOn) {
      uint8_t patched[8] = {};
      memcpy(patched, data, dlc);
      if (uApPatch30a(patched, dlc, true)) {
        const esp_err_t e = uApSendFrameSafe(bus, 0x30Au, dlc, patched, session);
        if (e == ESP_OK) uApSimTxOk++; else uApSimTxFail++;
      }
    }
    return;
  }

  if (id == 0x3A1u && dlc == 8u && (data[6] & 0x0Fu) == 2u) {
    if (uApChecksum3a1(data) != data[7]) return;
    bool simOn = false;
    portENTER_CRITICAL(&uApMux);
    UapFrameCache &c = uApStock3a1[bus];
    c.valid = true; c.bus = bus; c.dlc = 8u; c.ms = stamp;
    memcpy(c.data, data, 8u);
    session=uApSession;
    simOn = uApSimActiveLocked();
    portEXIT_CRITICAL(&uApMux);
    if (simOn) {
      uint8_t patched[8] = {};
      memcpy(patched, data, 8u);
      if (uApPatch3a1(patched, 8u, true)) {
        const esp_err_t e = uApSendFrameSafe(bus, 0x3A1u, 8u, patched, session);
        if (e == ESP_OK) uApSimTxOk++; else uApSimTxFail++;
      }
    }
    return;
  }

  if (id == 0x3C2u && dlc == 8u && (data[0] & 0x03u) == 0u) {
    bool simOn = false;
    portENTER_CRITICAL(&uApMux);
    uApStock3c2.valid = true; uApStock3c2.bus = bus; uApStock3c2.dlc = 8u; uApStock3c2.ms = stamp;
    memcpy(uApStock3c2.data, data, 8u);
    session=uApSession;
    simOn = uApSimActiveLocked();
    portEXIT_CRITICAL(&uApMux);
    if (simOn) {
      uint8_t patched[8] = {};
      memcpy(patched, data, 8u);
      if (uApPatch3c2(patched, 8u)) {
        const esp_err_t e = uApSendFrameSafe(bus, 0x3C2u, 8u, patched, session);
        if (e == ESP_OK) uApSimTxOk++; else uApSimTxFail++;
      }
    }
    return;
  }

  if (id == 0x102u && dlc == 8u) {
    bool simOn = false;
    portENTER_CRITICAL(&uApMux);
    uApStock102.valid = true; uApStock102.bus = bus; uApStock102.dlc = 8u; uApStock102.ms = stamp;
    memcpy(uApStock102.data, data, 8u);
    session=uApSession;
    simOn = uApSimActiveLocked();
    portEXIT_CRITICAL(&uApMux);
    if (simOn) {
      uint8_t patched[8] = {};
      memcpy(patched, data, 8u);
      if (uApPatch102(patched, 8u)) {
        const esp_err_t e = uApSendFrameSafe(bus, 0x102u, 8u, patched, session);
        if (e == ESP_OK) uApSimTxOk++; else uApSimTxFail++;
      }
    }
    return;
  }

  if (id == 0x2E1u && dlc == 8u && (data[0] & 0x07u) == 0u) {
    bool simOn = false;
    portENTER_CRITICAL(&uApMux);
    uApStock2e1.valid = true; uApStock2e1.bus = bus; uApStock2e1.dlc = 8u; uApStock2e1.ms = stamp;
    memcpy(uApStock2e1.data, data, 8u);
    session=uApSession;
    simOn = uApSimActiveLocked();
    portEXIT_CRITICAL(&uApMux);
    if (simOn) {
      uint8_t patched[8] = {};
      memcpy(patched, data, 8u);
      if (uApPatch2e1(patched, 8u)) {
        const esp_err_t e = uApSendFrameSafe(bus, 0x2E1u, 8u, patched, session);
        if (e == ESP_OK) uApSimTxOk++; else uApSimTxFail++;
      }
    }
    return;
  }
}

// ─── Periodic State Machine Tick (called from canTaskTwai) ───

// Resolve direction from the current selection at the ARMED -> BEGIN transition.
static void uApStartLocked(uint32_t now) {
  uint8_t data[8]={},bus=0;
  if (!uApFresh293Locked(now,data,bus)) return;
  const uint8_t dir=data[3]>>4;
  uApActiveDir=(dir>=1 && dir<=4 && (int32_t)(uApStock293[bus].ms-uApSlotMs)>=0)
      ? dir : uint8_t(uApSlotType+1);
  uApSelectedSlot=uApSlotType;
  uApSawDriveGear=uKdGear==2 || uKdGear==4;
  uApPhase=UAP_BEGIN;
  uApRequest=UAP_REQ_BEGIN;
  uApLastReason=UAP_REASON_PENDING;
  uApPhaseMs=uApStartedMs=now;
  uApMotionStartMs=0;
  uApDeadlineMs=now+UAP_RUN_TIMEOUT_MS;
}

static void ultraAwayParkTick() {
  const uint32_t now = (uint32_t)millis();


  bool sendResend = false;
  uint8_t txBus = 0u, txReq = UAP_REQ_NONE, txDir = 0u;
  uint8_t txStock[8] = {};

  portENTER_CRITICAL(&uApMux);

  const uint32_t session=uApSession;
  // 2. Idle 120 s master auto-disarm
  if (uApEnabled && uApEnabledAtMs != 0u &&
      (uint32_t)(now - uApEnabledAtMs) >= UAP_ENABLE_TIMEOUT_MS &&
      (uApPhase == UAP_IDLE || uApPhase == UAP_DONE || uApPhase == UAP_FAULT)) {
    uApEnabled = false;
    uApEnabledAtMs = 0u;
    uApPhase = UAP_IDLE;
    uApRequest = UAP_REQ_NONE;

  }

  // 3. DONE -> auto-disarm after 1.5 s so Walk-Away Lock engages cleanly
  if (uApPhase == UAP_DONE && uApEnabled &&
      (uint32_t)(now - uApPhaseMs) >= UAP_DONE_DISARM_MS) {
    uApEnabled = false;
    uApEnabledAtMs = 0u;
    uApPhase = UAP_IDLE;
    uApRequest = UAP_REQ_NONE;
  }

  // 4. FAULT -> auto-recover to IDLE after 3 s so next Begin works without reboot
  if (uApPhase == UAP_FAULT && (uint32_t)(now - uApPhaseMs) >= UAP_FAULT_RECOVER_MS) {
    uApPhase = UAP_IDLE;
    uApRequest = UAP_REQ_NONE;
    uApPhaseMs = now ? now : 1u;
  }

  const bool stockFresh = uApAny293FreshLocked(now, UAP_STOCK_FRESH_MS);
  if (uApPhase == UAP_ARMED) {
    if ((uint32_t)(now-uApArmMs)>UAP_ARM_WINDOW_MS || uApModeConflictLocked()) {
      uApPhase=UAP_FAULT;
      uApPhaseMs=now;
      uApLastReason=uApModeConflictLocked()?UAP_REASON_DRIVE_MODE:UAP_REASON_TIMEOUT;
    } else if (stockFresh && uApReadyLocked(now)) {
      uApStartLocked(now);
    } else {
      uApLastReason=uApDasWaitBrake?UAP_REASON_WAIT_BRAKE:UAP_REASON_ARMED;
    }
  } else if (uApPhase==UAP_BEGIN || uApPhase==UAP_PARKING) {
    const bool driving=uKdGear==2 || uKdGear==4;
    if (driving) uApSawDriveGear=true;
    // Even a short maneuver may end before motion is confirmed. A return
    // to P must revoke requests immediately, without implying completion.
    const bool awaitingPark=uApLastReason==UAP_REASON_PARK_CONFIRM ||
        (uApSawDriveGear && uKdGear==1) || (uApSessionTxOk && uApDasParked);
    uint8_t fault=UAP_REASON_NONE;
    if ((int32_t)(now-uApDeadlineMs)>=0) fault=UAP_REASON_TIMEOUT;
    else if (!uApFeedbackLocked(now) || uKdGear==3) fault=UAP_REASON_FEEDBACK;
    else if (!awaitingPark && (!uApDasReady || uApDasWaitBrake || uApDasParked))
      fault=UAP_REASON_FEEDBACK;
    else if (!awaitingPark && !stockFresh) fault=UAP_REASON_STOCK_LOST;
    else if (!awaitingPark && (uint32_t)(now-(uApSessionTxOk?uApLastAcceptedMs:uApStartedMs))>=UAP_TX_STALL_MS)
      fault=UAP_REASON_TX_STALL;
    if (!fault && !awaitingPark && uApPhase==UAP_BEGIN && uApSlotMs &&
        uApSelectedSlot!=uApSlotType) fault=UAP_REASON_FEEDBACK;
    if (!fault && !awaitingPark && uApPhase==UAP_BEGIN) {
      // Two distinct, sustained speed observations and current gear/DAS evidence.
      const bool motion=uApSessionTxOk && driving && uKdMoving &&
          (int32_t)(uKdSpeedMs-uApStartedMs)>0 && (int32_t)(uKdGearMs-uApStartedMs)>0 &&
          (int32_t)(uApDasMs-uApStartedMs)>0;
      if (!motion) uApMotionStartMs=0;
      else if (!uApMotionStartMs || uApMotionGear!=uKdGear) {
        uApMotionStartMs=uKdSpeedMs;
        uApMotionGear=uKdGear;
      } else if ((int32_t)(uKdSpeedMs-uApMotionStartMs)>=50) {
        uApMotionSeen=true;
        uApPhase=UAP_PARKING;
        uApPhaseMs=now;
        uApLastReason=UAP_REASON_RUNNING;
      }
      if (uApPhase==UAP_BEGIN && ((uint32_t)(now-uApStartedMs)>UAP_ARM_WINDOW_MS ||
          (uKdStopped && !uApReadyLocked(now)))) fault=UAP_REASON_FEEDBACK;
    }
    if (fault) {
      uApPhase=UAP_FAULT;
      uApRequest=UAP_REQ_NONE;
      uApLastReason=fault;
      uApPhaseMs=now;
    } else if (awaitingPark) {
      // Never resume a request after entering the terminal confirmation window.
      if (uApLastReason!=UAP_REASON_PARK_CONFIRM) uApPhaseMs=now;
      uApRequest=UAP_REQ_NONE;
      uApLastReason=UAP_REASON_PARK_CONFIRM;
      if (uApSessionTxOk && (uApMotionSeen || uApMotionStartMs) &&
          uKdStopped && uKdGear==1 && uApDasParked) {
        if (!uApParkConfirmMs) uApParkConfirmMs=now;
        if ((uint32_t)(now-uApParkConfirmMs)>=600u && (int32_t)(uApDasMs-uApParkConfirmMs)>0) {
          uApPhase=UAP_DONE;
          uApLastReason=UAP_REASON_DONE;
          uApMayHaveStarted=false;
          uApPhaseMs=now;
        }
      } else uApParkConfirmMs=0;
      if (uApPhase!=UAP_DONE && (uint32_t)(now-uApPhaseMs)>3000u) {
        uApPhase=UAP_FAULT;
        uApLastReason=UAP_REASON_FEEDBACK;
        uApPhaseMs=now;
      }
    } else if ((uApPhase==UAP_PARKING || uApReadyLocked(now)) &&
               (!uApLastTxMs || (uint32_t)(now-uApLastTxMs)>=UAP_RESEND_293_MS) &&
               uApFresh293Locked(now,txStock,txBus)) {
      sendResend=true;
      txReq=uApRequest;
      txDir=uApActiveDir;
    }
  } else if (uApPhase == UAP_ABORTING) {
    if ((int32_t)(now - uApAbortUntilMs) >= 0) {
      uApPhase=UAP_FAULT;
      uApRequest=UAP_REQ_NONE;
      uApLastReason=UAP_REASON_STOP_FAILED;
      if (!uApLastErr) uApLastErr=ESP_ERR_TIMEOUT;
      uApPhaseMs = now ? now : 1u;

    } else if ((uApLastTxMs == 0u || (uint32_t)(now - uApLastTxMs) >= UAP_RESEND_293_MS) &&
               uApFresh293Locked(now, txStock, txBus)) {
      sendResend = true;
      txReq = UAP_REQ_ABORT;
      txDir = 0u;
    }
  }

  portEXIT_CRITICAL(&uApMux);

  if (sendResend) uApSend293Now(txBus, txStock, txReq, txDir, now,session);
}

// ─── Web Control Actions ─────────────────────────────────────

static bool uApStop(bool disable) {
  const uint32_t now=millis();
  uint8_t bus=0,stock[8]={};
  portENTER_CRITICAL(&uApMux);
  if (disable) {uApEnabled=false;uApEnabledAtMs=0;}
  if (uApPhase==UAP_ABORTING) {
    portEXIT_CRITICAL(&uApMux);
    return false;
  }
  const bool needAbort=uApMayHaveStarted && (uApPhase==UAP_BEGIN || uApPhase==UAP_PARKING ||
      uApPhase==UAP_FAULT);
  const uint32_t session=++uApSession;
  uApMotionSeen=false;
  uApMotionStartMs=0;
  uApActiveDir=0;
  uApPhaseMs=now;
  uApLastTxMs=0;
  uApPhase=needAbort ? UAP_ABORTING : UAP_IDLE;
  uApRequest=needAbort ? UAP_REQ_ABORT : UAP_REQ_NONE;
  if (!needAbort) uApLastErr=0;
  uApLastReason=needAbort ? UAP_REASON_STOP_PENDING : UAP_REASON_ABORTED;
  uApAbortUntilMs=now+UAP_ABORT_HOLD_MS;
  const bool ready=needAbort && uApFresh293Locked(now,stock,bus);
  if (needAbort && !ready) uApLastErr=ESP_ERR_INVALID_STATE;
  portEXIT_CRITICAL(&uApMux);
  return !needAbort || (ready && uApSend293Now(bus,stock,UAP_REQ_ABORT,0,now,session));
}
static bool ultraAwayParkSetEnabled(bool on) {
  if (!on) return uApStop(true);
  portENTER_CRITICAL(&uApMux);
  const bool ok=uApPhase!=UAP_ABORTING;
  if (ok && !uApEnabled) {
    uApEnabled=true;
    uApEnabledAtMs=millis();
    if (!uApEnabledAtMs) uApEnabledAtMs=1;
    uApLastReason=UAP_REASON_NONE;
  }
  portEXIT_CRITICAL(&uApMux);
  return ok;
}

static bool ultraAwayParkBegin(String &errOut) {
  const uint32_t now = (uint32_t)millis();
  const uint32_t epoch=canTxEpochSnapshot();
  if (!epoch) {errOut="CAN 忙，请重试";return false;}
  bool ok = false;
  const char *errMsg = nullptr;
  portENTER_CRITICAL(&uApMux);
  const bool dasFresh   = (uApDasMs != 0u) && ((uint32_t)(now - uApDasMs) <= UAP_DAS_FRESH_MS);
  const bool stockFresh=uApAny293FreshLocked(now,UAP_STOCK_FRESH_MS);
  if (uApModeConflictLocked()) {
    uApLastReason=UAP_REASON_DRIVE_MODE;
    errMsg="请先关闭冲突的动力模式";
  } else if (canUsbPassive() || canTxAdministrativeHold || !p4CanAllRunning()) {
    errMsg="CAN 暂不可用";
  } else if (!uApEnabled) {
    errMsg = "请先打开离车泊入总开关";
  } else if (dasFresh && uApDasParked) {
    errMsg = "车辆已处于泊车完成状态";
  } else if (!stockFresh) {
    errMsg = "未检测到新鲜的原厂 0x293 报文（请确认车辆已唤醒）";
  } else if (ultraAwayParkBusyLocked()) {
    errMsg = "当前已在泊车或中止流程中";
  } else {
    uApMayHaveStarted=false;
    uApAbortAccepted=false;
    uApMotionStartMs=0;
    uApSession++; uApEpoch=epoch;
    uApEnabledAtMs = now ? now : 1u;
    uApArmMs = now ? now : 1u;
    uApPhaseMs = now ? now : 1u;
    uApDeadlineMs = now + UAP_RUN_TIMEOUT_MS;
    uApAbortUntilMs = 0u;
    uApLastTxMs = 0u;
    uApSessionTxOk = 0u;
    uApLastErr = 0;
    uApMotionSeen=false; uApStartedMs=now; uApLastAcceptedMs=0;
    uApParkConfirmMs = 0u;
    uApActiveDir=0;
    if (uApReadyLocked(now)) uApStartLocked(now);
    else {
      uApPhase=UAP_ARMED;
      uApRequest=UAP_REQ_NONE;
      uApLastReason=uApDasWaitBrake ? UAP_REASON_WAIT_BRAKE : UAP_REASON_ARMED;
    }
    ok = true;
  }
  portEXIT_CRITICAL(&uApMux);
  if (errMsg) errOut = errMsg;
  return ok;
}

static bool ultraAwayParkAbort() { return uApStop(false); }

static const char *uApPhaseName(uint8_t ph) {
  switch (ph) {
    case UAP_ARMED:    return "armed";
    case UAP_BEGIN:    return "begin";
    case UAP_PARKING:  return "parking";
    case UAP_ABORTING: return "aborting";
    case UAP_DONE:     return "done";
    case UAP_FAULT:    return "fault";
    case UAP_IDLE:
    default:           return "idle";
  }
}

static const char *uApReasonText(uint8_t r) {
  switch (r) {
    case UAP_REASON_STOP_PENDING: return "本地已停止，正在重试中止请求";
    case UAP_REASON_STOP_FAILED: return "中止请求未入队，请立即确认车辆状态";
    case UAP_REASON_WAIT_BRAKE: return "待命中 · 车辆正在等待制动";
    case UAP_REASON_PARK_CONFIRM: return "已停止输出，等待停车确认";
    case UAP_REASON_ARMED:      return "已待命 · 等待停稳、选择车位及车机就绪";
    case UAP_REASON_PENDING: return "已就绪 · 等待车辆运动反馈";
    case UAP_REASON_FEEDBACK: return "车辆反馈不足 · 已停止输出";
    case UAP_REASON_RUNNING: return "检测到车辆运动 · 请持续监护";
    case UAP_REASON_DONE:       return "车辆反馈泊入完成 · 请确认锁车";
    case UAP_REASON_ABORTED:    return "已停止本次请求，请确认车辆状态";
    case UAP_REASON_TIMEOUT:    return "超时自动退出";
    case UAP_REASON_STOCK_LOST: return "原厂 0x293 报文中断，已安全退出";
    case UAP_REASON_TX_STALL:   return "发送停滞 · 已停止输出";
    case UAP_REASON_DRIVE_MODE: return "越野/漂移模式开启时禁止离车泊入";
    default:                    return "空闲待机";
  }
}

static String ultraAwayParkStatsJson() {
  const uint32_t now = (uint32_t)millis();
  bool enabled, simActive, dasFresh, ready, parked, waitBrake, stockFresh, slotFresh;
  bool v30a, v3a1, v3c2, v102, v2e1;
  uint8_t phase, reason, slotType, activeDir;
  uint32_t txOk, txFail, simTxOk, simTxFail, restores, slotRx;
  uint32_t remainRunMs = 0u, remainEnMs = 0u;
  int32_t lastErr;

  portENTER_CRITICAL(&uApMux);
  enabled    = uApEnabled;
  phase      = uApPhase;
  reason     = uApLastReason;
  simActive  = uApSimActiveLocked();
  dasFresh   = (uApDasMs != 0u) && ((uint32_t)(now - uApDasMs) <= UAP_DAS_FRESH_MS);
  ready      = uApDasReady;
  parked     = uApDasParked;
  waitBrake  = uApDasWaitBrake;
  stockFresh = uApAny293FreshLocked(now, UAP_STOCK_FRESH_MS);
  slotFresh  = (uApSlotMs != 0u) && ((uint32_t)(now - uApSlotMs) <= UAP_SLOT_FRESH_MS);
  slotType   = uApSlotType;
  slotRx     = uApSlotRx;
  activeDir  = uApActiveDir;
  v30a       = uApStock30a.valid && (uint32_t)(now - uApStock30a.ms) <= UAP_SIM_FRESH_MS;
  v3a1       = false;
  for (uint8_t b = 0; b < P4_CAN_COUNT; ++b) {
    if (uApStock3a1[b].valid && (uint32_t)(now - uApStock3a1[b].ms) <= UAP_SIM_FRESH_MS) v3a1 = true;
  }
  v3c2       = uApStock3c2.valid && (uint32_t)(now - uApStock3c2.ms) <= UAP_SIM_FRESH_MS;
  v102       = uApStock102.valid && (uint32_t)(now - uApStock102.ms) <= UAP_SIM_FRESH_MS;
  v2e1       = uApStock2e1.valid && (uint32_t)(now - uApStock2e1.ms) <= UAP_SIM_FRESH_MS;
  txOk       = uApTxOk;
  txFail     = uApTxFail;
  simTxOk    = uApSimTxOk;
  simTxFail  = uApSimTxFail;
  restores   = uApRestoreCount;
  lastErr    = uApLastErr;
  if ((phase == UAP_ARMED || phase == UAP_BEGIN || phase == UAP_PARKING) &&
      uApDeadlineMs != 0u && (int32_t)(uApDeadlineMs - now) > 0) {
    remainRunMs = (uint32_t)(uApDeadlineMs - now);
  }
  if (enabled && uApEnabledAtMs != 0u) {
    const uint32_t el = (uint32_t)(now - uApEnabledAtMs);
    remainEnMs = el >= UAP_ENABLE_TIMEOUT_MS ? 0u : (UAP_ENABLE_TIMEOUT_MS - el);
  }
  portEXIT_CRITICAL(&uApMux);

  String j;
  j.reserve(560);
  JsonWriterArduino jw(j);
  jw.boolean("ok", true);
  jw.boolean("stopPending",phase==UAP_ABORTING);
  jw.boolean("stopFailed",reason==UAP_REASON_STOP_FAILED);
  jw.boolean("enabled", enabled);
  jw.boolean("simActive", simActive);
  jw.string("phase", uApPhaseName(phase));
  jw.u32("reasonCode", reason);
  jw.string("reasonText", uApReasonText(reason));
  jw.boolean("dasFresh", dasFresh);
  jw.boolean("ready", ready);
  jw.boolean("parked", parked);
  jw.boolean("waitBrake", waitBrake);
  jw.boolean("stock293Fresh", stockFresh);
  jw.boolean("slotFresh", slotFresh);
  jw.u32("slotType", slotType);
  jw.u32("slotRx", slotRx);
  jw.u32("activeDir", activeDir);
  jw.boolean("sim30a", v30a);
  jw.boolean("sim3a1", v3a1);
  jw.boolean("sim3c2", v3c2);
  jw.boolean("sim102", v102);
  jw.boolean("sim2e1", v2e1);
  jw.u32("remainRunSec", remainRunMs / 1000u);
  jw.u32("remainEnSec", remainEnMs / 1000u);
  jw.u32("txOk", txOk);  // transport admissions only
  jw.u32("txFail", txFail);
  jw.u32("simTxOk", simTxOk);
  jw.u32("simTxFail", simTxFail);
  jw.u32("restores", restores);
  jw.i32("lastErr", lastErr);
  jw.finish();
  return j;
}
