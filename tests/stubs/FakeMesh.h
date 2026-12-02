#pragma once
#include <Mesh.h>
#define FIRMWARE_BUILD_DATE "02 Dec 2026"
#define FIRMWARE_VERSION "BlastMesh-0.1.0-dev"
struct NodePrefs {
 char node_name[32]="Test";uint8_t tx_power_dbm=22;double node_lat=0,node_lon=0;
 uint8_t multi_acks=0,advert_loc_policy=0,sf=8,cr=5,disable_fwd=0,path_hash_mode=0;
 float freq=927.875,bw=62.5;
};
struct Clock {uint32_t now=1796200000;uint32_t getCurrentTime(){return now;}void setCurrentTime(uint32_t n){now=n;}};
struct Radio {uint32_t getEstAirtimeFor(int){return 1000;}};
inline Radio radio_driver;
class MyMesh {
 NodePrefs prefs;Clock clock;mesh::Packet pkt;
public:
 struct {uint8_t pub_key[32]{};}self_id;
 int sent=0;
 NodePrefs* getNodePrefs(){return &prefs;}Clock* getRTCClock(){return &clock;}
 mesh::Packet* createGroupDatagram(uint8_t,const mesh::GroupChannel&,const uint8_t*,size_t){return &pkt;}
 void baseSend(mesh::Packet*){++sent;}
 void handleCommand(uint32_t,char*,char* reply){strcpy(reply,"OK");}
};
