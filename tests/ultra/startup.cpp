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
 puts("PASS silent boot, USB passive and YL, live CHASSIS, expired CHASSIS");
}
