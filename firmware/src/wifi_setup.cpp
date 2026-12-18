#include <WiFi.h>
#include <time.h>
#include "config.h"
#include "wifi_setup.h"

bool wifi_connect() 
{
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);

    if (!WiFi.config(LOCAL_IP, GATEWAY, SUBNET, UPSTREAM_DNS)) {
	Serial0.println("WiFi.config rejected");
	return false;
    }

    WiFi.begin(WIFI_SSID, WIFI_PASS);

    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED) {
	if (millis() - start > WIFI_TIMEOUT_MS) {
	    Serial0.printf("WiFi status %d, give up\n", WiFi.status());
	    return false;
	}

	delay(250);
    }

    Serial0.print("IP: ");
    Serial0.println(WiFi.localIP());
    Serial0.print("Gateway: ");
    Serial0.println(WiFi.gatewayIP());
    Serial0.print("DNS stations: ");
    Serial0.println(WiFi.dnsIP());

    return true;
}

bool wifi_sync_time() 
{
    configTzTime(TZ, NTP_1, NTP_2);

    struct tm now;
    for (int attempt = 0; attempt < 3; attempt++) {
	if (getLocalTime(&now, NTP_TIMEOUT_MS)) {
	    Serial0.println(&now, "Time: %Y-%m-%d %H:%M:%S");
	    return true;
	}

	Serial0.printf("NTP try %d unsuccessful\n", attempt + 1);
    }

    return false;
}
