#pragma once
#include <Arduino.h>
#include <openssl/evp.h>
#define PAYLOAD_TYPE_GRP_TXT 5
namespace mesh {
struct GroupChannel {uint8_t hash[1];uint8_t secret[32];};
struct Packet {uint8_t path_len=2;bool isRouteFlood()const{return true;}float getSNR()const{return 4.0f;}};
struct Utils {static void sha256(uint8_t* out,size_t n,const uint8_t* p,int len){uint8_t h[32];EVP_Digest(p,len,h,nullptr,EVP_sha256(),nullptr);memcpy(out,h,n);}};
}
