#pragma once
#include <openssl/evp.h>
#include <vector>
#include <cstring>
// Host adapter only: exercise the same SHA-256 algorithm through OpenSSL.
class SHA256 {
 std::vector<uint8_t> data;
public:void reset(){data.clear();}void update(const void* p,size_t n){auto b=(const uint8_t*)p;data.insert(data.end(),b,b+n);}
 void finalize(void* out,size_t n){uint8_t h[32];EVP_Digest(data.data(),data.size(),h,nullptr,EVP_sha256(),nullptr);memcpy(out,h,n);}
};
