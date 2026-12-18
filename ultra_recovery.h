#pragma once
// Called with the TX barrier held, before changing the recovery epoch.
// Keep durable choices. Never resume a one-shot action on replacement controllers.
static void ultraResetForCanRecovery() {
  portENTER_CRITICAL(&ultraDrvMux);
  ++uApSession;
  uApEnabled=false;
  uApPhase=UAP_IDLE;uApRequest=UAP_REQ_NONE;uApEpoch=0;
  uApDasMs=uApSlotMs=uApParkConfirmMs=0;
  uApLastReason=UAP_REASON_NONE;
  uApMotionSeen=false; uApSessionTxOk=0;
  uApMayHaveStarted=uApAbortAccepted=uApSawParkedClear=false; uApMotionStartMs=0;
  uApRestoreRemain=0; uApRestoreNextMs=0;
  uApActiveDir=0;uApLastErr=0;
  for(auto &c:uApStock293)c={};
  for(auto &c:uApStock3a1)c={};
  uApStock30a=uApStock102=uApStock2e1=uApStock3c2={};
  uKdActive=uKdHolding=false; uKdPreemptLeft=0;
  uKdPrimaryGearMs=uKdGearMs=uKdSpeedMs=uKdPedalMs=0;uKdMoving=false; uKdGear=uKdPedalPct=0;
  uKdBrakePressed=false; uKdBrakeMs=0;uKdStopped=false;
  u334TplDlc=0;u334TplMs=u293LastTxMs=u334LastTxMs=0;
  uStockDriveMode=255;uDiTcMode=255;
  uBoostOn=uSlipStartOn=uOffroadOn=uEspOffOn=false;uTcRestoreUntilMs=0;
  memset(uPedalHist,0,sizeof(uPedalHist));
  portEXIT_CRITICAL(&ultraDrvMux);
  portENTER_CRITICAL(&ultraStrobeMux);
  uStrobeRunning=uStrobeHoldToRun=uStrobeTplValid=uStrobeWaitLong=false;
  uStrobePulls=0;uStrobeNeedRxOverride=uStrobeNeedEdgeTx=false;
  portEXIT_CRITICAL(&ultraStrobeMux);
  ultraWinkStop();
  portENTER_CRITICAL(&sruMux);
  sruCarEpoch=sruStockEpoch=0;
  sruCarValid=sruStockValid=sruGoalValid=false;
  portEXIT_CRITICAL(&sruMux);
  portENTER_CRITICAL(&ultraBattMux);
  uBatt132Seen=uBatt292Seen=uBatt352Seen=uBatt352MuxMode=uBattTempSeen=uBattCellSeen=false;
  for(auto &candidate:uBattCandidate)candidate={};
  uBatt132BodyMs=0;
  portEXIT_CRITICAL(&ultraBattMux);
  portENTER_CRITICAL(&ultraDragMux);
  uHudSpeedMs=uHudSpeedBodyMs=uHudTurnMs=0;
  uDragState=UDRAG_IDLE;uRollArmed=false;uRollStartUs=0;
  portEXIT_CRITICAL(&ultraDragMux);
  eapNrAwaitStock=true;
  eapNrAttemptMs=eapNrConsumedRxMs=0;
  eapNrStockMs=0;
}
