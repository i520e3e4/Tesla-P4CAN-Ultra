#include "Arduino.h"
int p4CanHandles[]={1,1,1},p4CanOnline[]={1,1,1};
uint32_t p4CanTxAccepted[3]={},p4CanTxRejected[3]={},p4CanLastRxMs[3]={};
struct twai_message_t{uint32_t identifier;uint8_t extd,rtr,data_length_code,data[8];};
int twai_transmit_v2(int,twai_message_t*,int){assert(held);++countTx;return rc;}
#include "service_settings.h"
static bool ultraFastBootSave(){return true;}
#include "eap_anti_restart.h"
int main(){
 chinaRestoreEnabled=eapNrFrameValid=eapNrEnabled=true;eapNrFrameLen=6;
 gateParked=true;rc=ESP_OK;
 for(int i=0;i<20;i++){tmMs+=50;eapNrTick();}
 assert(!countTx && !uBootPrimeRecorded);
 p4CanLastRxMs[P4_CHASSIS]=tmMs;
 passive=true;eapNrTick();assert(countTx==0);
 passive=false;yl=true;eapNrTick();assert(countTx==0);
 yl=false;eapNrTick();assert(countTx==1 && uBootPrimeRecorded);
 tmMs+=3000;eapNrTick();assert(countTx==1);
 // An isolated last frame cannot authorize a 2.5s tail of transmissions.
 tmMs+=100;p4CanLastRxMs[1]=tmMs;eapNrTick();int before=countTx;
 for(int i=0;i<3000;i++){++tmMs;eapNrTick();}
 assert(countTx==before);
 uint8_t stock[8]={};eapNrObserve331(1,0x331,6,stock,tmMs);
 rc=ESP_ERR_TIMEOUT;before=countTx;
 for(int i=0;i<1000;++i){p4CanLastRxMs[1]=++tmMs;eapNrTick();}
 assert(countTx>before && countTx-before<=20);
 rc=0;tmMs+=6000;before=countTx;
 for(int i=0;i<500;++i){p4CanLastRxMs[1]=++tmMs;eapNrTick();}
 assert(countTx==before);
 eapNrAwaitStock=true;eapNrStockMs=0;eapNrTick();assert(countTx==before);
 p4CanLastRxMs[1]=tmMs; eapNrObserve331(1,0x331,6,stock,tmMs);eapNrTick();assert(countTx==before+1);
 assert(eapNrArmedMs==tmMs);
 eapNrPersisted=true;eapNrSetEnabled(false);stock[1]=2;eapNrObserve331(1,0x331,6,stock,++tmMs);
 assert(!eapNrPersisted);assert(eapNrSetEnabled(true)&&eapNrPersisted);
 // The adapter records each successful receive before the service tick.
 p4CanLastRxMs[1]=tmMs;eapNrTick();
 // Stable 10 Hz chassis traffic must still allow the configured 50 ms cadence.
 before=countTx;
 for(int n=1;n<=100;n++){
   tmMs+=10;
   if(n%10==0)p4CanLastRxMs[1]=tmMs;
   eapNrTick();
 }
 assert(countTx-before==20);
 before=countTx;
 for(int n=1;n<=100;n++) {
   tmMs+=10;
   if(n%10==0)p4CanLastRxMs[1]=tmMs;
   eapNrTick();
 }
 assert(countTx-before==20);
 puts("PASS silent boot, USB passive and YL, live CHASSIS, expired CHASSIS");
}
