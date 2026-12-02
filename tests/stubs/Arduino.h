#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <algorithm>
#include <deque>
#include <vector>
extern uint32_t fakeNow;
inline uint32_t millis(){return fakeNow;}
class Print {
public:
 virtual ~Print()=default;
 virtual size_t write(uint8_t)=0;
 size_t write(const uint8_t* b,size_t n){for(size_t i=0;i<n;i++)write(b[i]);return n;}
};
class Stream:public Print {
public:virtual int available()=0;virtual int read()=0;virtual int peek()=0;virtual void flush()=0;
};
class Wire:public Stream {
public:
 std::deque<uint8_t> input;std::vector<uint8_t> output;int room=64;
 int available()override{return input.size();}int read()override{if(input.empty())return -1;auto x=input.front();input.pop_front();return x;}
 int peek()override{return input.empty()?-1:input.front();}void flush()override{}
 int availableForWrite(){return room;}
 size_t write(uint8_t c)override{output.push_back(c);return 1;}
};
extern Wire Serial;
