#pragma once
#include <cstdint>
#include <cmath>
#include <cstdlib>
#include <cstring>
#define LOW 0
#define HIGH 1
#define OUTPUT 1
#define INPUT_PULLUP 2
#define ESP_ARDUINO_VERSION_MAJOR 3
#define RTC_DATA_ATTR
typedef int gpio_num_t;
enum { ESP_SLEEP_WAKEUP_UNDEFINED = 0, ESP_SLEEP_WAKEUP_EXT0 = 2 };
inline int mockPins[64];
inline unsigned long mockMs = 0;
inline int digitalRead(int p) { return mockPins[p] ? LOW : HIGH; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline void delay(unsigned long ms) { mockMs += ms; }
inline unsigned long millis() { return mockMs; }
inline void ledcAttach(int, int, int) {}
inline void ledcWrite(int, int) {}
inline void rtc_gpio_pullup_en(gpio_num_t) {}
inline void rtc_gpio_pulldown_dis(gpio_num_t) {}
inline void rtc_gpio_deinit(gpio_num_t) {}
inline void esp_sleep_enable_ext0_wakeup(gpio_num_t, int) {}
inline bool mockSlept = false;
inline void esp_deep_sleep_start() { mockSlept = true; }
inline int esp_sleep_get_wakeup_cause() { return 0; }
struct Arduino_DataBus {};
struct Arduino_ESP32LCD8 : Arduino_DataBus { Arduino_ESP32LCD8(int,int,int,int,int,int,int,int,int,int,int,int) {} };
struct Arduino_GFX {
  uint16_t fb[170][320]; int rot = 1;
  bool begin() { return true; }
  void fillScreen(uint16_t c) { for (int y=0;y<170;y++) for (int x=0;x<320;x++) fb[y][x]=c; }
  void fillRect(int x, int y, int w, int h, uint16_t c) {
    for (int j=0;j<h;j++) for (int i=0;i<w;i++) { int X=x+i, Y=y+j;
      if (rot==3) { X=319-X; Y=169-Y; }
      if (X>=0&&Y>=0&&X<320&&Y<170) fb[Y][X]=c; } }
  void setRotation(int r) { rot = r; }
  void displayOff() {}
};
struct Arduino_ST7789 : Arduino_GFX { Arduino_ST7789(Arduino_DataBus*, int, int, bool, int, int, int, int, int, int) {} };
