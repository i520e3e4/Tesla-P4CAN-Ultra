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
 sample(false);ultraAwayParkSetEnabled(true);
 assert(ultraAwayParkBegin(err));
 assert(!uApSimActiveLocked());
 ultraDriveSetModes(1,-1,-1,-1);
 assert(!uSlipStartOn);
 for(int i=0;i<100;i++){tmMs+=50;sample();ultraAwayParkTick();}
 assert(uApPhase!=UAP_PARKING && uApLastReason==UAP_REASON_TX_STALL);
 assert(!uApSessionTxOk);
 rc=0;sample();assert(ultraAwayParkBegin(err));
 tmMs+=50;sample();ultraAwayParkTick();
 assert(uApSessionTxOk>0);
 rc=2;
 for(int i=0;i<50;i++){tmMs+=50;sample();ultraAwayParkTick();}
 assert(uApLastReason==UAP_REASON_TX_STALL);
 gateParked=false;ultraDriveSetModes(-1,-1,1,-1);
 assert(!uEspOffOn);
 uKdActive=uKdEnabled=true;uKdPreemptLeft=2;u334TplMs=tmMs;u334TplDlc=8;
 countTx=0;gateAPActive=true;ultraDriveTick();gateAPActive=false;
 gateSummoning=true;tmMs+=25;ultraDriveTick();gateSummoning=false;assert(!countTx);
 uKdActive=true;uKdGear=4;uint8_t g[8]={};g[2]=32;g[4]=255;
 ultraDriveObserve(P4_BODY,0x118,8,g,1,tmMs);assert(!uKdActive&&uKdGear!=4);
 sample();rc=0;assert(ultraAwayParkBegin(err));ultraAwayParkTick();
 assert(uApSessionTxOk && uApPhase==UAP_BEGIN);
 auto move=[](){
   tmMs+=50;sample();
   uint8_t v[8]={0,0x80,0x20};
   ultraDriveObserve(P4_BODY,0x257,8,v,1,tmMs);ultraAwayParkTick();
 };
 move();assert(uApPhase==UAP_PARKING);
 gateParked=true;
 for(int i=0;i<15;i++)move();
 assert(uApPhase==UAP_PARKING);
 for(int i=0;i<15;i++){tmMs+=50;sample(false,1,true);ultraAwayParkTick();}
 assert(uApPhase==UAP_DONE);
 sample();assert(ultraAwayParkBegin(err));ultraAwayParkTick();move();
 tmMs+=700;uApStock293[0].ms=tmMs;ultraAwayParkTick();
 assert(uApPhase==UAP_FAULT && !uApSimActiveLocked());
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
 speed(500);tmMs+=20;speed(525);tmMs+=25000;speed(1750);assert(!uPb0100Ms);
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
