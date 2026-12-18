#include "Arduino.h"
#include "summon_state_pure.h"
#include "runtime_gate_pure.h"
#include "ultra_drive_modes.h"
#include "ultra_away_park.h"
#include "ultra_battery_health.h"
#include "ultra_hud_drag.h"
#include "auto_blinker_pure.h"
constexpr int STALK_IDLE=0; int activeTurn=0;
BlinkerTxRequestStatePure blinkerTxRequestState{};
#include "ultra_strobe.h"
static bool blinkAccept=false;static int blinkCalls=0;
uint32_t blinkLegacyWinkOwner=0;
uint8_t oneShotSource=0;
void blinkerTxCancelLegacyLocked(){oneShotSource=0;}
bool requestBlinkerTx(uint8_t d,uint8_t src,uint32_t token,uint32_t now,bool wink){
 assert(wink);
 ++blinkCalls;
 return blinkAccept&&blinkerTxArmPure(blinkerTxRequestState,d,src,token,now);
}
#include "ultra_wink_wiper.h"
bool sruCarValid=true,sruStockValid=true,sruGoalValid=true;
uint32_t sruCarEpoch=1,sruStockEpoch=1,eapNrStockMs=1;
bool eapNrAwaitStock=false;
uint32_t eapNrAttemptMs=0,eapNrConsumedRxMs=0;
#include "ultra_recovery.h"
static void sample(bool ready=true,int gear=4,bool parked=false) {
  auto &c=uApStock293[0];c.valid=true;c.dlc=8;c.ms=tmMs;
  uApSlotMs=tmMs;uApSlotType=1;
  uApDasMs=tmMs;uApDasReady=ready;uApDasParked=parked;
  uint8_t g[8]={};g[2]=gear<<5;
  ultraDriveObserve(P4_BODY,0x118,8,g,1,tmMs);
  uint8_t v[8]={0,0x40,0x1f};
  ultraDriveObserve(P4_BODY,0x257,8,v,1,tmMs);
}
int main(){
 String err;
 // 1. 0x39B DAS_status2 must NEVER corrupt 0x399 DAS_status autopark flags
 uint8_t d399[8]={0,0,0,0x01,0,0,0,0}; // ready=1, parked=0, waitBrake=0
 uint8_t d39b[8]={0,0,0,0x06,0,0,0,0}; // unrelated DAS_status2 bits
 ultraAwayParkObserve(P4_CHASSIS,0x399,8,d399,tmMs);
 ultraAwayParkObserve(P4_CHASSIS,0x39B,8,d39b,tmMs);
 assert(uApDasReady && !uApDasParked && !uApDasWaitBrake);

 // 2. Master switch enables seat/belt/door sim immediately (driver can exit before motion)
 sample(false);ultraAwayParkSetEnabled(true);
 assert(uApSimActiveLocked());
 assert(ultraAwayParkBegin(err));
 assert(uApPhase==UAP_ARMED && !countTx);
 // 3. 0x24E is optional (Vision Autopark) & waitBrake does NOT block ready transition; code=12 when stock dir=0
 uApSlotMs=0;uApSlotType=0xFF;uApDasReady=true;uApDasWaitBrake=true;ultraAwayParkTick();
 assert(uApPhase==UAP_BEGIN && uApActiveDir==0);
 // Drive mode interlock while away-park active
 ultraDriveSetModes(1,-1,-1,-1);
 assert(!uSlipStartOn);
 // 4. TX stall triggers FAULT when controller refuses TX
 rc=2;
 for(int i=0;i<50;i++){tmMs+=50;sample();ultraAwayParkTick();}
 assert(uApPhase==UAP_FAULT && uApLastReason==UAP_REASON_TX_STALL);
 assert(!uApSessionTxOk);
 // 5. Healthy TX promotes BEGIN -> PARKING even if DAS_autoparkReady drops 1->0 or gear shifts through N
 rc=0;sample();assert(ultraAwayParkBegin(err));
 assert(uApSessionTxOk>0 && uApPhase==UAP_BEGIN);
 for(int i=0;i<35;i++){tmMs+=50;sample(false,3,false);ultraAwayParkTick();}
 assert(uApPhase==UAP_PARKING && uApSimActiveLocked());
 // 6. Vehicle 0x399 parked=1 completes cleanly -> DONE, stops sim, schedules 3-pass restore
 sample(false,1,true);ultraAwayParkTick();
 assert(uApPhase==UAP_DONE && !uApSimActiveLocked() && uApRestoreRemain==3);
 // 7. Abort while BUSY retries until accepted
 ultraAwayParkSetEnabled(true);sample();assert(ultraAwayParkBegin(err));
 assert(uApPhase==UAP_BEGIN);
 int prev=countTx;
 held=true;assert(!ultraAwayParkSetEnabled(false));held=false;
 assert(uApLastErr!=0 && uApPhase==UAP_ABORTING && !uApEnabled);
 tmMs+=50;sample();ultraAwayParkTick();
 assert(uApPhase==UAP_IDLE && countTx==prev+1 && uApLastErr==0);
 // 8. Drive mode & Kickdown checks remain intact
 ultraResetForCanRecovery();
 gateParked=false;ultraDriveSetModes(-1,-1,1,-1);
 assert(!uEspOffOn);
 uKdActive=uKdEnabled=true;uKdPreemptLeft=2;u334TplMs=tmMs;u334TplDlc=8;
 countTx=0;gateAPActive=true;ultraDriveTick();gateAPActive=false;
 gateSummoning=true;tmMs+=25;ultraDriveTick();gateSummoning=false;assert(!countTx);
 uKdActive=true;uKdGear=4;uint8_t g[8]={};g[2]=32;g[4]=255;
 ultraDriveObserve(P4_BODY,0x118,8,g,1,tmMs);assert(!uKdActive&&uKdGear!=4);
 // 9. Aborting a never-launched, timed-out session must not generate 0x293 abort
 ultraResetForCanRecovery();countTx=0;
 sample(false);ultraAwayParkSetEnabled(true);assert(ultraAwayParkBegin(err));
 tmMs+=30001;sample(false);ultraAwayParkTick();assert(uApPhase==UAP_FAULT);
 ultraAwayParkAbort();assert(!countTx);
 ultraResetForCanRecovery();
 yl=true;uint8_t stopped[8]={0,0x40,0x1f};ultraDriveObserve(P4_PARTY,0x257,8,stopped,1,tmMs);
 uint8_t parked[8]={};parked[2]=32;
 ultraDriveObserve(P4_PARTY,0x118,8,parked,1,tmMs);
 assert(uKdGear==1 && ultraDriveSetModes(-1,-1,1,-1));
 uint8_t drive[8]={};drive[2]=128;
 ultraDriveObserve(P4_PARTY,0x118,8,drive,1,tmMs+1);
 assert(uKdGear==4 && !uEspOffOn && !ultraOwnsChassis());
 yl=false;ultraResetForCanRecovery();
 countTx=0;ultraAwayParkSetEnabled(false);countTx=0;
 uApStock102.valid=true;uApStock102.ms=tmMs-9000;uApStock102.dlc=8;
 ultraAwayParkSetEnabled(false);
 for(int i=0;i<5;++i){tmMs+=25;ultraAwayParkTick();}
 assert(countTx==0 && uApRestoreCount==0);
 ultraStrobeSetRunning(true);ultraStrobeTick();assert(!countTx);
 uint8_t stalk[4]={};stalk[0]=leftStalkChecksumPure(stalk,0);
 ultraStrobeObserve(0,0x249,4,stalk,tmMs);ultraStrobeSetRunning(true);ultraStrobeTick();
 assert(countTx==1);tmMs+=350;ultraStrobeTick();assert(countTx==1);
 uint8_t volt[8]={0x40,0x9c,0x9c,0xff},v[8]={0,0,100};
 ultraHudDragObserve(0,0x257,8,v,tmMs);
 ultraBatteryObserve(0,0x132,8,volt,tmMs);
 ultraHudStatsJson();assert(kv["speedOk"]=="1" && kv["powerKw"]=="-4.0");
 tmMs+=60000;ultraHudStatsJson();assert(kv["speedOk"]=="0" && kv["powerOk"]=="0");
 ultraBatteryStatsJson();assert(kv["hvSeen"]=="0");
 for(unsigned nominal:{512u,513u,514u}) {
   ultraResetForCanRecovery();
   uint64_t raw=uint64_t(nominal)|(200ULL<<11)|(200ULL<<22)|(200ULL<<33);
   uint8_t d[8];memcpy(d,&raw,8);
   for(int k=0;k<20;k++){
     tmMs+=100;ultraBatteryObserve(P4_BODY,0x352,8,d,tmMs);
     if(k==0)assert(!uBatt352Seen);
   }
   assert(uBatt352Seen && !uBatt352MuxMode && uBattFullKwhX10==nominal);
 }
 ultraResetForCanRecovery();
 uint64_t legacy=514ULL|(200ULL<<11);
 uint8_t energy[8]={};memcpy(energy,&legacy,8);ultraBatteryObserve(0,0x352,8,energy,tmMs);
 assert(!uBatt352MuxMode);
 legacy=600ULL|(220ULL<<11);memcpy(energy,&legacy,8);ultraBatteryObserve(0,0x352,8,energy,tmMs);
 assert(uBatt352Seen && uBattFullKwhX10==600);
 uint8_t mux0[8]={0,0,0xb8,0xb,0xdc,5};
 ultraBatteryObserve(0,0x352,8,mux0,tmMs);
 assert(uBatt352MuxMode && uBattFullKwhX10==600 && uBattRemKwhX10==300);
 uPbDirty=true;failOpen=true;ultraDragSavePbIfDirty();assert(uPbDirty);
 failOpen=false;failWrite=true;ultraDragSavePbIfDirty();assert(uPbDirty);
 failWrite=false;ultraDragSavePbIfDirty();assert(!uPbDirty);
 auto speed=[](unsigned raw){
   uint8_t f[8]={};f[1]=(raw&15)<<4;f[2]=raw>>4;
   ultraHudDragObserve(0,0x257,8,f,tmMs);
 };
 speed(500);tmMs+=20;speed(525);tmMs+=25000;
 auto stale=ultraDragStatsJson();
 assert(stale.find("\"speedOk\":false")!=String::npos && uDragState==UDRAG_IDLE && !uHudSpeedKphX10);
 speed(1750);assert(!uPb0100Ms);
 uint8_t stock;passive=true;ultraDriveSetModes(-1,-1,-1,1);
 assert(ultraDriveEffectiveModeSnapshot(stock)==stock && stock==255);
 passive=false;ultraDriveSetModes(-1,-1,-1,0);
 speed(500);tmMs+=20;speed(525);
 for(int i=1;i<=20;i++){tmMs+=250;speed(525+62*i);}
 assert(uPb0100Ms==5000 && uPbDirty);
 ultraWinkStart();ultraWinkTick();assert(!uWinkRunning && !uWinkStepIdx && blinkCalls==1);
 blinkAccept=true;ultraWinkStart();ultraWinkTick();assert(uWinkRunning && uWinkStepIdx==1);
 ultraWinkStop();assert(!blinkerTxRequestState.pendingDir);
 sample();uApEnabled=true;uApPhase=UAP_PARKING;
 uKdPreemptLeft=2;uStrobeRunning=true;uWinkRunning=true;
 const auto previous=uApSession;
 ultraResetForCanRecovery();
 assert(previous!=uApSession && !uApEnabled && !uApStock293[0].valid);
 assert(!uKdPreemptLeft && !uWinkRunning && !uStrobeRunning && !sruStockValid && !uHudSpeedMs);
 puts("PASS park, drive, recovery, stale HUD, energy, Drag PB and wink ownership");
}
