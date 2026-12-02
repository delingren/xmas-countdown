#include <Arduino.h>
// https://github.com/tzapu/WiFiManager
#include <WiFiManager.h>
#include <sntp.h>
#include <time.h>

#include <ESP32-HUB75-VirtualMatrixPanel_T.hpp>

/**
 * Dot matrix panel setup
 */

#define R1 25
#define G1 26
#define B1 27
#define R2 14
#define G2 12
#define B2 13

#define ADDR_A 23
#define ADDR_B 19
#define ADDR_C 5
#define ADDR_D 17
#define ADDR_E -1

#define CLK 16
#define LAT 4
#define OE 15

HUB75_I2S_CFG mxconfig(/* w= */ 64, /*h= */ 32, /* chain= */ 4,
                       {R1, G1, B1, R2, G2, B2, ADDR_A, ADDR_B, ADDR_C, ADDR_D,
                        ADDR_E, LAT, OE, CLK},
                       HUB75_I2S_CFG::SHIFTREG, HUB75_I2S_CFG::TYPE138,
                       /* doublebuffer= */ false,
                       /* i2sspeed= */ HUB75_I2S_CFG::HZ_8M,
                       /* latblank= */ 2, /* clockphase= */ false,
                       /* min_refresh_rate= */ 60,
                       /* color_depth_bits= */ 8);

MatrixPanel_I2S_DMA physicalDisplay(mxconfig);

VirtualMatrixPanel_T<CHAIN_TOP_RIGHT_DOWN> matrix(2, 2, 64, 32);

/**
 * Captive portal settings
 */
const int provisionButton = 0;  // BOOT button on most boards
const uint32_t provisionPressMs = 3000;
const char* provisionSSID = "MERRY-XMAS";
WiFiManager wifiManager;

/**
 * NTP server setup
 */
const char* ntpServer = "north-america.pool.ntp.org";
// Why do we not care about the timezone here?

/**
 * Timer setup
 */
hw_timer_t* timer = NULL;
volatile SemaphoreHandle_t timerSemaphore;
void ARDUINO_ISR_ATTR onTimer() { xSemaphoreGiveFromISR(timerSemaphore, NULL); }

const boolean test = false;
time_t time_xmas;
boolean countdown_finished = false;

void setup() {
  Serial.begin(115200);

  // Set up dot matrix display panel
  physicalDisplay.begin();
  matrix.setDisplay(physicalDisplay);

  drawBackground();

  pinMode(provisionButton, INPUT_PULLUP);
  WiFi.mode(WIFI_STA);

  // Set up WiFi
  Serial.println("Setting up WiFi...");

  // One minute timeout
  wifiManager.setConfigPortalTimeout(60);

  // Use saved WiFi credentials; open the portal if it fails
  if (!wifiManager.autoConnect(provisionSSID)) {
    Serial.println("WiFi setup failed. Rebooting in 3s...");
    delay(3000);
    ESP.restart();
  }

  Serial.println("WiFi setup complete.");

  // Sync time with NTP server
  configTime(0, 0, ntpServer);

  // Wait for the sync to be completed.
  Serial.println("Waiting for NTP time synchronization...");
  while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.print("\nTime synchronized: ");
  Serial.println(time(nullptr));

  // Set up timer to trigger an update every second.
  timerSemaphore = xSemaphoreCreateBinary();
  // Set timer resolution to 1Mhz; trigger the timer ervery 1M cycles (1s).
  timer = timerBegin(/* frequency = */ 1000000);
  timerAttachInterrupt(timer, &onTimer);
  timerAlarm(timer, /* alarm_value = */
             1000000, /* autoreload = */ true,
             /* reload_count = */ 0);

  time_t time_now = time(nullptr);
  time_xmas = test ? time(nullptr) + 5 : target_xmas(time_now);

  Serial.print("Xmas epoch: ");
  Serial.println(time_xmas);
  
  long difference = (long)difftime(time_xmas, time_now);
  if (difference >= 0) {
    drawCountdownText();
  }
}

void loop() {
  static uint32_t pressedAt = 0;
  if (digitalRead(provisionButton) == LOW) {
    if (!pressedAt) {
      pressedAt = millis();
    }
    if (millis() - pressedAt > provisionPressMs) {
      Serial.println("Entering provisioning mode...");
      wifiManager.startConfigPortal(provisionSSID);
      // Reboot regardless if provisioning was successful
      Serial.println("Rebooting in 3s...");
      delay(3000);
      ESP.restart();
    }
  } else {
    pressedAt = 0;
  }

  // We only update once per second.
  if (xSemaphoreTake(timerSemaphore, 0) != pdTRUE) {
    return;
  }

  animateSnowFlakes();

  if (countdown_finished) {
    return;
  }

  time_t time_now = time(nullptr);
  long difference = (long)difftime(time_xmas, time_now);

  if (difference < 0) {
    countdown_finished = true;
    // Redraw the background to clear the countdown text.
    drawBackground();
    drawChristmasText();
  } else {
    animateCountdown(difference);
  }
}

#include "../assets/snowflake.c"
#include "../assets/snowman.c"
#include "../assets/tree.c"

constexpr int snowflake_count = 5;
const int snowflake_params[snowflake_count][3] = {
    {1, 0, 36}, {42, 20, 64}, {78, 42, 64}, {98, 0, 14}, {120, 0, 37}};
int snowflake_y[snowflake_count];

void drawBackground() {
  matrix.fillScreen(0);
  matrix.drawRGBBitmap(0, 5, tree, 41, 59);
  matrix.drawRGBBitmap(78, 14, snowman, 50, 50);
}

void drawCountdownText() {
  matrix.setTextSize(1);

  matrix.setCursor(61, 2);
  matrix.setTextColor(matrix.color565(255, 255, 255), 0);
  matrix.print("DAYS");

  matrix.setCursor(52, 22);
  matrix.setTextColor(matrix.color565(0, 255, 0));
  matrix.print("'TIL");

  matrix.setCursor(52, 32);
  matrix.setTextColor(matrix.color565(255, 0, 0), 0);
  matrix.print("XMAS");

  matrix.setCursor(52, 42);
  matrix.setTextColor(matrix.color565(255, 255, 0), 0);
  matrix.print("2026");
}

void drawChristmasText() {
  matrix.setTextSize(1);
  matrix.setCursor(49, 2);
  matrix.setTextColor(matrix.color565(255, 0, 0));
  matrix.print("MERRY");

  matrix.setCursor(37, 12);
  matrix.setTextColor(matrix.color565(0, 255, 0));
  matrix.print("CHRISTMAS");

  matrix.setCursor(61, 22);
  matrix.setTextColor(matrix.color565(255, 255, 255));
  matrix.print("&");

  matrix.setTextSize(1);
  matrix.setCursor(49, 32);
  matrix.setTextColor(matrix.color565(255, 0, 0));
  matrix.print("HAPPY");

  matrix.setCursor(55, 42);
  matrix.setTextColor(matrix.color565(255, 255, 0));
  matrix.print("NEW");

  matrix.setCursor(52, 52);
  matrix.setTextColor(matrix.color565(0, 0, 255));
  matrix.print("YEAR");
}

void animateSnowFlakes() {
  static uint16_t white = matrix.color565(255, 255, 255);
  static uint16_t black = matrix.color565(0, 0, 0);

  for (int i = 0; i < snowflake_count; i++) {
    int max_y = snowflake_params[i][2];
    int h = min(max_y - snowflake_y[i], 7);
    if (snowflake_y[i] >= snowflake_params[i][1] && snowflake_y[i] < max_y) {
      matrix.drawBitmap(snowflake_params[i][0], snowflake_y[i], snowflake, 6, h,
                        black);
    }
    if (++snowflake_y[i] > max_y + 3) {
      snowflake_y[i] = snowflake_params[i][1];
    }
    h = min(max_y - snowflake_y[i], 7);
    if (snowflake_y[i] >= snowflake_params[i][1] && snowflake_y[i] < max_y) {
      matrix.drawBitmap(snowflake_params[i][0], snowflake_y[i], snowflake, 6, h,
                        white);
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
    matrix.setTextSize(1);
    matrix.setCursor(43, 2);
    matrix.setTextColor(matrix.color565(255, 255, 255), 0);
    matrix.printf("%02d", days);
  }

  static bool show_colon = true;
  show_colon = !show_colon;
  matrix.setTextSize(1);
  matrix.setTextColor(matrix.color565(255, 255, 255), 0);
  matrix.setCursor(40, 12);
  matrix.printf(show_colon ? "%02d:%02d:%02d" : "%02d %02d %02d", hours,
                minutes, seconds);
}

/*
 * Target Xmas based on current time.
 * If it's January, we celabrate the previous Xmas.
 * Otherwise, we count down to the next Xmas.
 */
time_t target_xmas(time_t now) {
  struct tm lt;
  localtime_r(&now, &lt);
  int year = lt.tm_year + 1900;
  if (lt.tm_mon == 0) {  // January -> still celebrating last Xmas
    year -= 1;
  }

  struct tm t = {};
  t.tm_year = year - 1900;
  t.tm_mon = 11;  // December (0-based)
  t.tm_mday = 25;
  t.tm_hour = 8; // We are in GMT-8 zone
  t.tm_min = 0;
  t.tm_sec = 0;
  t.tm_isdst = 0;  // Dec never uses DST
  return mktime(&t);
}