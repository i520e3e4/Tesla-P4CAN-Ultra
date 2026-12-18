#pragma once
#include <stdint.h>
#include <string.h>

// Single NVS value. All fields are bytes so the on-disk format has no
// ABI-dependent alignment. Legacy settings remain readable until first save.
struct UltraAmbientConfig {
  uint8_t version=1, enabled=0, power=1, protoCfg=0, mode=0;
  uint8_t r=0x0e, g=0xa5, b=0xe9, bri=70, effect=0x89, speed=50;
  uint8_t syncAp=1, syncKd=1, syncTurn=1, syncGear=1, syncSleep=1, addrType=0;
  char mac[20]={}, name[32]={};

  bool valid() const {
    return version==1 && enabled<=1 && power<=1 && protoCfg<=3 && mode<=1 &&
        bri<=100 && effect>=0x80 && effect<=0x9f && speed<=100 &&
        syncAp<=1 && syncKd<=1 && syncTurn<=1 && syncGear<=1 && syncSleep<=1 &&
        addrType<=1 && !mac[sizeof(mac)-1] && !name[sizeof(name)-1];
  }
  UltraAmbientConfig resetFeatures() const {
    UltraAmbientConfig defaults{};
    memcpy(defaults.mac,mac,sizeof(mac));
    memcpy(defaults.name,name,sizeof(name));
    defaults.addrType=addrType;
    return defaults;
  }
};
static_assert(sizeof(UltraAmbientConfig)==69,"Ambient storage format changed");

template<class Store>
static bool ultraAmbientCommit(Store &s,const UltraAmbientConfig &next) {
  if (!next.valid()) return false;
  constexpr const char *key="ambCfg1";
  if (s.putBytes(key,&next,sizeof(next))!=sizeof(next)) return false;
  UltraAmbientConfig check{};
  return s.getBytes(key,&check,sizeof(check))==sizeof(check) &&
      memcmp(&check,&next,sizeof(next))==0;
}
