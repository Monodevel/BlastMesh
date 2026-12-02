#include <cassert>
#include <iostream>
#include <FakeMesh.h>
#include "blastmesh/BaseUSB.h"
uint32_t fakeNow=2000;Wire Serial;
static std::vector<std::vector<uint8_t>> drain() {
 std::vector<std::vector<uint8_t>> frames;
 size_t i=0;
 while(i<Serial.output.size()){
  assert(Serial.output[i++]=='>');assert(i+2<=Serial.output.size());
  unsigned n=Serial.output[i]|unsigned(Serial.output[i+1])<<8;i+=2;assert(i+n<=Serial.output.size());
  frames.emplace_back(Serial.output.begin()+i,Serial.output.begin()+i+n);i+=n;
 }
 Serial.output.clear();return frames;
}
static std::vector<uint8_t> request(BaseUSB& usb,std::vector<uint8_t> b,uint8_t want) {
 Serial.input.push_back('<');Serial.input.push_back(b.size());Serial.input.push_back(0);
 for(auto c:b)Serial.input.push_back(c);
 for(int i=0;i<30;i++)usb.loop();
 for(auto& f:drain())if(f[0]==want)return f;
 assert(false);return {};
}
static std::vector<uint8_t> cli(const char* text){std::vector<uint8_t> v{66};v.insert(v.end(),text,text+strlen(text));return v;}
int main(){
 MyMesh mesh;BaseUSB usb;usb.begin(mesh);
 auto info=request(usb,{22,3},13);assert(info.size()==82 && info[3]==8 && info[2]==0);
 assert(request(usb,{1,0,0,0,0,0,0,0},5).size()==62);
 std::vector<uint8_t> send{3,0,0};uint32_t stamp=mesh.getRTCClock()->now;
 const auto* p=(const uint8_t*)&stamp;send.insert(send.end(),p,p+4);send.push_back('x');
 request(usb,send,1);assert(mesh.sent==0); // default-deny
 request(usb,cli("base.tx on"),29);request(usb,send,0);assert(mesh.sent==1);
 request(usb,send,1);assert(mesh.sent==1); // rate limit
 fakeNow+=10000;request(usb,send,1);assert(mesh.sent==1); // identical retry, even after minimum interval
 send.back()='y';request(usb,send,0);assert(mesh.sent==2);
 mesh::GroupChannel channel[8];uint8_t hash;const uint8_t pub[16]={0x8b,0x33,0x87,0xe9,0xc5,0xcd,0xea,0x6a,0xc9,0xe5,0xed,0xba,0xa1,0x15,0xcd,0x72};
 mesh::Utils::sha256(&hash,1,pub,16);assert(usb.search(&hash,channel,8)>=1);
 mesh::Packet pkt;uint8_t msg[9]={};memcpy(msg,&stamp,4);msg[5]='R';msg[6]=':';msg[7]=' ';msg[8]='z';
 usb.receive(&pkt,PAYLOAD_TYPE_GRP_TXT,channel[0],msg,sizeof(msg));
 usb.receive(&pkt,PAYLOAD_TYPE_GRP_TXT,channel[0],msg,sizeof(msg));
 auto received=request(usb,{10},17);assert(received.size()==15 && received.back()=='z');request(usb,{10},10);
 usb.receive(&pkt,PAYLOAD_TYPE_GRP_TXT,channel[0],msg,3);request(usb,{10},10); // truncated ciphertext plaintext rejected
 msg[8]='q';usb.receive(&pkt,PAYLOAD_TYPE_GRP_TXT,channel[0],msg,sizeof(msg));fakeNow+=120001;request(usb,{10},10);
 // Malformed/fragmented serial frame times out and the next handshake recovers.
 Serial.input={'<',20,0,1};usb.loop();fakeNow+=1001;request(usb,{22,3},13);
 // With no UART capacity, requests stay bounded; loop returns and later drains intact.
 Serial.room=0;Serial.input={'<',1,0,5};usb.loop();assert(Serial.output.empty());Serial.room=7;
 for(int i=0;i<20;i++)usb.loop();assert(drain()[0][0]==9);
 // Bounded receive queue: ninth distinct message is dropped, the first eight remain readable.
 for(int i=0;i<9;i++){msg[8]='A'+i;usb.receive(&pkt,PAYLOAD_TYPE_GRP_TXT,channel[0],msg,sizeof(msg));}
 for(int i=0;i<8;i++){auto f=request(usb,{10},17);assert(f.back()=='A'+i);}
 request(usb,{10},10);
 // A finite dedup window permits a legitimate identical message after expiry.
 fakeNow+=300001;msg[8]='z';usb.receive(&pkt,PAYLOAD_TYPE_GRP_TXT,channel[0],msg,sizeof(msg));
 assert(request(usb,{10},17).back()=='z');
 request(usb,cli("base.tx off"),29);send.back()='z';request(usb,send,1);assert(mesh.sent==2);
 std::cout<<"USB: handshake, default deny, interval, dedup, RX queue, expiry, resync, backpressure OK\n";
}
