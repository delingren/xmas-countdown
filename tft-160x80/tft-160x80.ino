#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Arduino.h>
#include <SPI.h>

#define CONFIG_IDF_TARGET_ESP32C5 1

#if CONFIG_IDF_TARGET_ESP32C5
#define TFT_SCLK 0
#define TFT_MOSI 1
#define TFT_RST 3
#define TFT_DC 4
#define TFT_CS 5
#else  // ESP32-C3 SuperMini
#define TFT_SCLK 4
#define TFT_MOSI 6
#define TFT_RST 8
#define TFT_DC 9
#define TFT_CS 10
#endif

Adafruit_ST7735 display = Adafruit_ST7735(&SPI, TFT_CS, TFT_DC, TFT_RST);

void drawBackground();
void drawCountdownText();
void drawChristmasText();
void animateSnowFlakes();
void animateCountdown(long);

#include "../common.c"

void setup(void) {
  // Initialize the TFT display
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  display.initR(INITR_MINI160x80_PLUGIN);
  display.setRotation(3);
  display.setTextWrap(false);

  drawBackground();

  setup_common();
}

void loop() { loop_common(); }

#include "snowflake.c"
#include "snowman.c"
#include "tree.c"

constexpr int snowflake_count = 5;
const int snowflake_params[snowflake_count][3] = {
    {1, 0, 46}, {42, 0, 41}, {106, 0, 48}, {130, 0, 16}, {150, 0, 47}};
int snowflake_y[snowflake_count];

void drawBackground() {
  display.fillScreen(0);
  display.drawRGBBitmap(0, 7, tree, TREE_W, TREE_H);
  display.drawRGBBitmap(98, 17, snowman, SNOWMAN_W, SNOWMAN_H);
}

void drawCountdownText() {
  display.setTextSize(1);

  display.setCursor(64, 36);
  display.setTextColor(display.color565(0, 255, 0));
  display.print("'TIL");

  display.setCursor(64, 48);
  display.setTextColor(display.color565(255, 0, 0), 0);
  display.print("XMAS");

  display.setCursor(64, 60);
  display.setTextColor(display.color565(255, 255, 0), 0);
  display.print(year_xmas);
}

void animateSnowFlakes() {
  static uint16_t white = display.color565(255, 255, 255);
  static uint16_t black = display.color565(0, 0, 0);

  for (int i = 0; i < snowflake_count; i++) {
    int max_y = snowflake_params[i][2];
    int h = min(max_y - snowflake_y[i], 7);
    if (snowflake_y[i] >= snowflake_params[i][1] && snowflake_y[i] < max_y) {
      display.drawBitmap(snowflake_params[i][0], snowflake_y[i], snowflake, 6,
                         h, black);
    }
    if (++snowflake_y[i] > max_y + 3) {
      snowflake_y[i] = snowflake_params[i][1];
    }
    h = min(max_y - snowflake_y[i], 7);
    if (snowflake_y[i] >= snowflake_params[i][1] && snowflake_y[i] < max_y) {
      display.drawBitmap(snowflake_params[i][0], snowflake_y[i], snowflake, 6,
                         h, white);
    }
  }
}

void animateCountdown(long difference) {
  // Sync with NTP once a day to calibrate our clock.
  const long NTP_SYNC_INTERVAL = 24 * 60 * 60 * 1000;  // 24 hours
  static long lastSync = 0;
  long millisNow = millis();
  if (millisNow - lastSync > NTP_SYNC_INTERVAL) {
    lastSync = millisNow;
    configTime(0, 0, ntpServer);
  }

  sntp_sync_status_t syncStatus = sntp_get_sync_status();
  if (syncStatus == SNTP_SYNC_STATUS_COMPLETED) {
    // TODO: display a notification on the panel
    Serial.println("Time synchronized.");
  }

  static int current_days = -1;

  int seconds = difference % 60;
  int minutes = (difference / 60) % 60;
  int hours = (difference / 3600) % 24;
  int days = difference / (3600 * 24);

  if (days != current_days) {
    current_days = days;
    display.setTextSize(1);
    display.setCursor(55, 12);
    display.setTextColor(display.color565(255, 255, 255), 0);
    display.printf("%02d", days);
  }

  display.setCursor(73, 12);
  display.setTextColor(display.color565(255, 255, 255), 0);
  display.print("DAYS");

  static bool show_colon = true;
  show_colon = !show_colon;
  display.setTextColor(display.color565(255, 255, 255), 0);
  display.setCursor(52, 24);
  display.printf(show_colon ? "%02d:%02d:%02d" : "%02d %02d %02d", hours,
                 minutes, seconds);
}

void drawChristmasText() {
  display.setTextSize(1);
  display.setCursor(63, 4);
  display.setTextColor(display.color565(255, 0, 0));
  display.print("MERRY");

  display.setCursor(51, 16);
  display.setTextColor(display.color565(0, 255, 0));
  display.print("CHRISTMAS");

  display.setCursor(75, 28);
  display.setTextColor(display.color565(255, 255, 255));
  display.print("&");

  display.setTextSize(1);
  display.setCursor(63, 40);
  display.setTextColor(display.color565(255, 0, 0));
  display.print("HAPPY");

  display.setCursor(69, 52);
  display.setTextColor(display.color565(255, 255, 0));
  display.print("NEW");

  display.setCursor(66, 64);
  display.setTextColor(display.color565(0, 0, 255));
  display.print("YEAR");
}