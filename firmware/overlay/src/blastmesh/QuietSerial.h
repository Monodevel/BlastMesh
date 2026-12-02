#pragma once
#include <Arduino.h>
// Application diagnostics must never interleave with Companion frames.
class BlastLog : public Stream {
public:
 int available() override { return 0; }
 int read() override { return -1; }
 int peek() override { return -1; }
 void flush() override {}
 size_t write(uint8_t) override { return 1; }
 using Print::write;
};
extern BlastLog blastLog;

