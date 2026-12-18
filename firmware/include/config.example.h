
#include <Arduino.h>

static const char *WIFI_SSID = "...";
static const char *WIFI_PASS = "...";

static IPAddress LOCAL_IP(192, 168, 0, 50);

static IPAddress GATEWAY(192, 168, 0, 1);
static IPAddress SUBNET(255, 255, 255, 0);
static IPAddress UPSTREAM_DNS(1, 1, 1, 1);

static const char *NTP_1 = "pool.ntp.org";
static const char *NTP_2 = "time.nist.gov";
static const char *TZ = "CET-1CEST,M3.5.0/2,M10.5.0/3";

const uint32_t WIFI_TIMEOUT_MS = 20000;
const uint32_t NTP_TIMEOUT_MS = 10000;
