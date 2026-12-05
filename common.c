// https://github.com/tzapu/WiFiManager
#include <WiFiManager.h>
#include <sntp.h>
#include <time.h>

#include "soc/soc_caps.h"

/**
 * Captive portal settings
 */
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
int year_xmas;
boolean countdown_finished = false;

/*
 * Target Xmas based on current time.
 * If it's January, we celabrate the previous Xmas.
 * Otherwise, we count down to the next Xmas.
 */
void target_xmas(time_t now) {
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
  t.tm_hour = 8;  // We are in GMT-8 zone
  t.tm_min = 0;
  t.tm_sec = 0;
  t.tm_isdst = 0;  // Dec never uses DST

  time_xmas = mktime(&t);
  year_xmas = year;
}

void setup_common() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

#if SOC_WIFI_SUPPORT_5G
  WiFi.setBandMode(WIFI_BAND_MODE_5G_ONLY);
#endif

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
  if (!test) {
    configTime(0, 0, ntpServer);

    // Wait for the sync to be completed.
    Serial.println("Waiting for NTP time synchronization...");
    while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) {
      delay(1000);
      Serial.print(".");
    }
    Serial.print("\nTime synchronized: ");
    Serial.println(time(nullptr));
  }

  time_t time_now = time(nullptr);
  target_xmas(time_now);
  if (test) {
    time_xmas = time_now + 5;
  }

  Serial.print("Xmas epoch: ");
  Serial.println(time_xmas);

  long difference = (long)difftime(time_xmas, time_now);
  if (difference >= 0) {
    drawCountdownText();
  }

  // Set up timer to trigger an update every second.
  timerSemaphore = xSemaphoreCreateBinary();
  // Set timer resolution to 1Mhz; trigger the timer ervery 1M cycles (1s).
  timer = timerBegin(/* frequency = */ 1000000);
  timerAttachInterrupt(timer, &onTimer);
  timerAlarm(timer, /* alarm_value = */
             500000, /* autoreload = */ true,
             /* reload_count = */ 0);
}

void loop_common() {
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
