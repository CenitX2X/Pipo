#pragma once
#include "Arduino.h"
enum{UPDATE_SIZE_UNKNOWN};struct Up{size_t n=0;bool begin(int){n=0;return true;} size_t write(uint8_t*,size_t k){n+=k;return k;} bool end(bool){return n>100;} void abort(){} bool hasError(){return n<=100;}};inline Up Update;