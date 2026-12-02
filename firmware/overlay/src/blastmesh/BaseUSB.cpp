#include "BaseUSB.h"
#include "TrafficPolicy.h"
#include "QuietSerial.h"
#ifdef BLASTMESH_HOST_TEST
#include <FakeMesh.h>
#else
#include "../../examples/simple_repeater/MyMesh.h"
#endif
#include <Preferences.h>
#include <SHA256.h>
#undef Serial

BlastLog blastLog;
BaseUSB baseUSB;
static AirBudget air;
static uint32_t read32(const uint8_t* p) { uint32_t v; memcpy(&v,p,4); return v; }
static void put32(uint8_t* p,uint32_t v) { memcpy(p,&v,4); }

void BaseUSB::channel(int idx,mesh::GroupChannel& ch) const {
 memset(&ch,0,sizeof(ch)); memcpy(ch.secret,channels[idx].key,16);
 mesh::Utils::sha256(ch.hash,sizeof(ch.hash),channels[idx].key,16);
}
void BaseUSB::begin(MyMesh& m) {
 mesh=&m;
 Preferences p;
 if(p.begin("blastmesh",true)) {
   if(p.getBytesLength("channels-v1")==sizeof(channels)) p.getBytes("channels-v1",channels,sizeof(channels));
   p.end();
 }
 for(auto& ch:channels) ch.name[31]=0;
 if(!channels[0].name[0]) {
   strcpy(channels[0].name,"Public");
   const uint8_t pub[16]={0x8b,0x33,0x87,0xe9,0xc5,0xcd,0xea,0x6a,0xc9,0xe5,0xed,0xba,0xa1,0x15,0xcd,0x72};
   memcpy(channels[0].key,pub,16);
 }
 air.begin(millis()); ready=true;
}
void BaseUSB::reply(const uint8_t* data,size_t n) {
 if(!n || n>176 || outCount==4) { ++dropped; return; }
 Frame& f=output[(outHead+outCount)%4]; f.len=n; memcpy(f.data,data,n); ++outCount;
}
void BaseUSB::error(uint8_t code) { uint8_t b[]={1,code}; reply(b,2); }
void BaseUSB::expire() {
 while(msgCount && uint32_t(millis()-messages[msgHead].at)>120000) {
   msgHead=(msgHead+1)%8; --msgCount; ++expired;
 }
}
bool BaseUSB::remember(uint8_t idx,const uint8_t* data,size_t len,bool store) {
 uint8_t digest[16]; SHA256 sha; sha.reset(); sha.update(&idx,1); sha.update(data,len); sha.finalize(digest,16);
 for(const auto& s:seen) if(s.valid && uint32_t(millis()-s.at)<300000 && !memcmp(digest,s.hash,16)) return false;
 if(!store)return true;
 Seen& s=seen[seenNext]; memcpy(s.hash,digest,16); s.at=millis(); s.valid=true; seenNext=(seenNext+1)%32; return true;
}
int BaseUSB::search(const uint8_t* hash,mesh::GroupChannel* dest,int max) {
 if(!ready)return 0;
 int n=0;
 for(int i=0;i<8 && n<max;++i) if(channels[i].name[0]) {
   mesh::GroupChannel ch; channel(i,ch);
   if(!memcmp(hash,ch.hash,sizeof(ch.hash)))dest[n++]=ch;
 }
 return n;
}
void BaseUSB::receive(mesh::Packet* pkt,uint8_t type,const mesh::GroupChannel& ch,const uint8_t* data,size_t len) {
 if(!ready || type!=PAYLOAD_TYPE_GRP_TXT || len<6 || data[4]!=0)return;
 size_t text=strnlen((const char*)data+5,len-5); if(!text || text>160)return;
 int idx=-1;
 for(int i=0;i<8;++i) {mesh::GroupChannel c; channel(i,c); if(channels[i].name[0] && !memcmp(c.secret,ch.secret,16)){idx=i;break;}}
 if(idx<0)return;
 if(!remember(idx,data,5+text)){++duplicates;return;}
 expire(); if(msgCount==8){++dropped;return;}
 Frame& f=messages[(msgHead+msgCount)%8]; size_t n=0;
 // Bridge asks for target version 3; old clients receive the original layout.
 if(appVer>=3){f.data[n++]=17; f.data[n++]=(int8_t)(pkt->getSNR()*4); f.data[n++]=0;f.data[n++]=0;}
 else f.data[n++]=8;
 f.data[n++]=idx; f.data[n++]=pkt->isRouteFlood()?pkt->path_len:0xff; f.data[n++]=0;
 memcpy(f.data+n,data,4);n+=4;memcpy(f.data+n,data+5,text);n+=text;
 f.len=n;f.at=millis();++msgCount;
}
void BaseUSB::dispatch(const uint8_t* b,size_t n) {
 uint8_t out[176]{}; NodePrefs* prefs=mesh->getNodePrefs();
 switch(b[0]) {
 case 22: // DEVICE_QUERY: advertise supported Companion protocol, not a full phone companion.
   if(n!=2){error(6);break;} appVer=b[1]; out[0]=13;out[1]=14;
   out[2]=0;out[3]=8; put32(out+4,0); // PIN not used on physical USB.
   strncpy((char*)out+8,FIRMWARE_BUILD_DATE,12);strncpy((char*)out+20,"Heltec V3",40);
   strncpy((char*)out+60,FIRMWARE_VERSION,20);out[80]=!prefs->disable_fwd;out[81]=prefs->path_hash_mode;reply(out,82);break;
 case 1:
   if(n<8){error(6);break;}app=true;
   out[0]=5;out[1]=2;out[2]=prefs->tx_power_dbm;out[3]=22; memcpy(out+4,mesh->self_id.pub_key,32);
   put32(out+36,(int32_t)(prefs->node_lat*1e6));put32(out+40,(int32_t)(prefs->node_lon*1e6));
   out[44]=prefs->multi_acks;out[45]=prefs->advert_loc_policy;
   put32(out+48,(uint32_t)(prefs->freq*1000));put32(out+52,(uint32_t)(prefs->bw*1000));
   out[56]=prefs->sf;out[57]=prefs->cr;strncpy((char*)out+58,prefs->node_name,31);
   reply(out,58+strnlen(prefs->node_name,31));break;
 case 5: if(n!=1){error(6);break;}out[0]=9;put32(out+1,mesh->getRTCClock()->getCurrentTime());reply(out,5);break;
 case 6: if(n!=5){error(6);break;}mesh->getRTCClock()->setCurrentTime(read32(b+1));reply(out,1);break;
 case 31:
   if(n!=2 || b[1]>=8){error(6);break;}out[0]=18;out[1]=b[1];memcpy(out+2,channels[b[1]].name,32);memcpy(out+34,channels[b[1]].key,16);reply(out,50);break;
 case 32: {
   if(n!=50 || b[1]>=8 || !memchr(b+2,0,32)){error(6);break;}
   Channel next[8];memcpy(next,channels,sizeof(next)); memcpy(next[b[1]].name,b+2,32);memcpy(next[b[1]].key,b+34,16);
   Preferences p; bool ok=p.begin("blastmesh",false);
   if(ok){ok=p.putBytes("channels-v1",next,sizeof(next))==sizeof(next);p.end();}
   if(!ok){error(2);break;}memcpy(channels,next,sizeof(next));reply(out,1);break;
 }
 case 10:
   if(n!=1){error(6);break;}expire();
   if(msgCount){Frame& f=messages[msgHead];reply(f.data,f.len);msgHead=(msgHead+1)%8;--msgCount;}
   else {out[0]=10;reply(out,1);}break;
 case 3: {
   // Conservative default: no Internet-to-RF transmission until explicitly enabled locally.
   if(!txEnabled){++txRejected;error(2);break;}
   if(n<8 || b[1]!=0 || b[2]>=8 || !channels[b[2]].name[0]){error(6);break;}
   size_t text=n-7, prefix=strnlen(prefs->node_name,31)+2;
   if(text+prefix>160 || memchr(b+7,0,text)){error(6);break;}
   uint32_t now=mesh->getRTCClock()->getCurrentTime(), stamp=read32(b+3);
   if(now>1000000000 && ((int64_t)now-stamp>120 || (int64_t)stamp-now>120)){error(6);break;}
   uint32_t cost=radio_driver.getEstAirtimeFor(5+prefix+text+40);
   if(!air.allow(millis(),cost)){++txRejected;error(2);break;}
   uint8_t data[165]{};memcpy(data,b+3,4);memcpy(data+5,prefs->node_name,prefix-2);memcpy(data+5+prefix-2,": ",2);memcpy(data+5+prefix,b+7,text);
   if(!remember(b[2],data,5+prefix+text,false)){++duplicates;error(2);break;}
   mesh::GroupChannel ch;channel(b[2],ch);
   mesh::Packet* pkt=mesh->createGroupDatagram(PAYLOAD_TYPE_GRP_TXT,ch,data,5+prefix+text);
   if(!pkt){error(2);break;}
   air.charge(millis(),cost);remember(b[2],data,5+prefix+text);
   mesh->baseSend(pkt);reply(out,1);break;
 }
 case 66: {
   if(n<3 || n>159 || memchr(b+1,0,n-1)||memchr(b+1,'\r',n-1)||memchr(b+1,'\n',n-1)){error(6);break;}
   char cmd[160]{};char result[160]{};memcpy(cmd,b+1,n-1);
   if(!strcmp(cmd,"base.status"))snprintf(result,sizeof(result),"USB=direct queued=%u dropped=%lu expired=%lu duplicates=%lu tx=%s rejected=%lu",msgCount,(unsigned long)dropped,(unsigned long)expired,(unsigned long)duplicates,txEnabled?"on":"off",(unsigned long)txRejected);
   else if(!strcmp(cmd,"base.tx on")){txEnabled=true;strcpy(result,"OK: USB-to-RF enabled until reboot; one gateway per RF area required");}
   else if(!strcmp(cmd,"base.tx off")){txEnabled=false;strcpy(result,"OK: USB-to-RF disabled");}
   else mesh->handleCommand(0,cmd,result);
   out[0]=29;memcpy(out+1,result,strnlen(result,159));reply(out,1+strnlen(result,159));break;
 }
 default:error(7);break;
 }
}
void BaseUSB::loop() {
 if(!ready)return;
 // Budget UART CPU per tick; never wait for an entire frame or host output.
 if(rxState && uint32_t(millis()-rxAt)>1000){rxState=0;rxPos=0;}
 for(int budget=0;budget<256 && Serial.available() && outCount<4;++budget) {
   int c=Serial.read();if(c<0)break;rxAt=millis();
   if(rxState==0){if(c=='<')rxState=1;}
   else if(rxState==1){rxLen=c;rxState=2;}
   else if(rxState==2){rxLen|=uint16_t(c)<<8;rxPos=0;rxState=rxLen && rxLen<=176?3:0;}
   else {rx[rxPos++]=c;if(rxPos==rxLen){rxState=0;dispatch(rx,rxLen);}}
 }
 expire();
 if(app && msgCount && outCount<3 && uint32_t(millis()-noticeAt)>=1000){uint8_t notice=0x83;reply(&notice,1);noticeAt=millis();}
 if(outCount) {
   Frame& f=output[outHead];int available=Serial.availableForWrite();
   for(int i=0;i<available && i<128 && outOffset<f.len+3;++i) {
     uint8_t c=outOffset==0?'>':outOffset==1?uint8_t(f.len):outOffset==2?uint8_t(f.len>>8):f.data[outOffset-3];
     if(Serial.write(c)!=1)break;++outOffset;
   }
   if(outOffset==f.len+3){outOffset=0;outHead=(outHead+1)%4;--outCount;}
 }
}
