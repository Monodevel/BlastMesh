#pragma once
#include <Arduino.h>
#include <Mesh.h>
class MyMesh;
class BaseUSB {
 struct Channel { char name[32]; uint8_t key[16]; } channels[8]{};
 struct Frame { uint16_t len; uint32_t at; uint8_t data[176]; } messages[8]{}, output[4]{};
 struct Seen { uint8_t hash[16]; uint32_t at; bool valid; } seen[32]{};
 uint8_t msgHead=0,msgCount=0,outHead=0,outCount=0,seenNext=0;
 uint16_t outOffset=0,rxLen=0,rxPos=0;
 uint8_t rxState=0,rx[176]{};
 uint32_t rxAt=0,noticeAt=0;
 bool ready=false,app=false,txEnabled=false;
 uint8_t appVer=0;
 MyMesh* mesh=nullptr;
 uint32_t dropped=0,expired=0,duplicates=0,txRejected=0;
 void reply(const uint8_t*,size_t);
 void error(uint8_t code);
 void dispatch(const uint8_t*,size_t);
 void channel(int,mesh::GroupChannel&) const;
 bool remember(uint8_t idx,const uint8_t* data,size_t len,bool store=true);
 void expire();
public:
 void begin(MyMesh&);
 void loop();
 int search(const uint8_t*,mesh::GroupChannel*,int);
 void receive(mesh::Packet*,uint8_t,const mesh::GroupChannel&,const uint8_t*,size_t);
};
extern BaseUSB baseUSB;
