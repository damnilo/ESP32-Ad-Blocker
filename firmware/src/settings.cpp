
#include "settings.h"
#include "HardwareSerial.h"
#include "IPAddress.h"
#include "config.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <cstring>

static volatile bool paused = false;
static IPAddress upstream = UPSTREAM_DNS;
static char list_url[160] = "https://raw.githubusercontent.com/damnilo/ESP32-Ad-Blocker/main/firmware/data/blocklist.bin";

static bool settings_save()
{
    File f = LittleFS.open("/config.json", "w");
    if (!f) {
        Serial0.println("config.json write fail");

        return false;
    }

    JsonDocument doc;
    doc["paused"] = paused;
    doc["upstream"] = upstream.toString();
    doc["list_url"] = list_url;

    if (serializeJson(doc, f) == 0) {
        f.close();
        Serial0.println("config.json write fail");

        return false;
    }

    f.close();

    return true;
}

bool setting_toggle()
{
    paused = !paused;

    if (!settings_save()) {
        paused = !paused;

        return false;
    }

    Serial0.printf("config paused %d\n", paused ? 1 : 0);

    return true;
}

bool settings_open() 
{
    paused = false;
    upstream = UPSTREAM_DNS;

    File f = LittleFS.open("/config.json", "r");
    if (!f) {
	Serial0.println("config.json missing, defaults");
	
	return false;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();

    if (err) {
	Serial0.println("config.json bad, defaults");

	return false;
    }

    paused = doc["paused"] | false;

    const char *up = doc["upstream"] | "1.1.1.1";
    if (!upstream.fromString(up)) {
	upstream = UPSTREAM_DNS;
    }

    const char *url = doc["list_url"] | list_url;
    strncpy(list_url, url, sizeof(list_url) - 1);
    list_url[sizeof(list_url) - 1] = '\0';

    Serial0.printf("config paused %d\n", paused ? 1 : 0);
    Serial0.print("config upstream ");
    Serial0.println(upstream);
    Serial0.printf("config list_url %s\n", list_url);

    return true;
}

bool settings_paused()
{
    return paused;
}

IPAddress settings_upstream()
{
    return upstream;
}

const char *settings_list_url()
{
    return list_url;
}
