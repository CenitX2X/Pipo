#pragma once
#include "Arduino.h"
extern bool HAYOJOS; extern int MM[5];
struct VL53L0X{ enum{RESULT_INTERRUPT_STATUS=0x13}; int n=0; void setTimeout(int){} bool init(){return HAYOJOS;} void setAddress(int a){n=a-0x30;} void setMeasurementTimingBudget(int){} void startContinuous(){} int readReg(int){return 7;} uint16_t readRangeContinuousMillimeters(){return MM[n];} bool timeoutOccurred(){return false;} };