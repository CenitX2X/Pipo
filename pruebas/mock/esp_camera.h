#pragma once
#include "Arduino.h"
enum{LEDC_CHANNEL_0,LEDC_TIMER_0,PIXFORMAT_GRAYSCALE,FRAMESIZE_QVGA,CAMERA_FB_IN_PSRAM,CAMERA_GRAB_LATEST,ESP_OK}; struct camera_config_t{int ledc_channel,ledc_timer,pin_d0,pin_d1,pin_d2,pin_d3,pin_d4,pin_d5,pin_d6,pin_d7,pin_xclk,pin_pclk,pin_vsync,pin_href,pin_sccb_sda,pin_sccb_scl,pin_pwdn,pin_reset,xclk_freq_hz,pixel_format,frame_size,fb_count,fb_location,grab_mode;};
struct camera_fb_t{uint8_t*buf;int width,height;}; inline int esp_camera_init(camera_config_t*){return ESP_OK;} extern camera_fb_t*esp_camera_fb_get(); inline void esp_camera_fb_return(camera_fb_t*){} typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x)
#define portEXIT_CRITICAL(x)
