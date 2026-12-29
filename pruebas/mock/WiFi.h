#pragma once
#include "Arduino.h"
enum{WIFI_AP};struct Wf{void mode(int){} bool softAP(const char*,const char*,int,int,int){return true;}};inline Wf WiFi;