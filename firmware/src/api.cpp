
#include "api.h"
#include "HardwareSerial.h"
#include "esp32-hal.h"
#include "stats.h"
#include "settings.h"
#include "lists.h"
#include "blocklist.h"
#include <WebServer.h>
#include <ArduinoJson.h>
#include <cstdint>
#include <cstring>

static WebServer server(80);

static void api_update()
{
    if (!blocklist_update()) {
        server.send(500, "application/json", "{\"ok\":false}");

        return;
    }

    JsonDocument doc;
    doc["ok"] = true;
    doc["domains"] = blocklist_count();

    String body;
    serializeJson(doc, body);
    server.send(200, "application/json", body);
}

static bool api_read_domain(char *out, size_t out_size)
{
    if (!server.hasArg("plain")) return false;

    JsonDocument doc;
    if (deserializeJson(doc, server.arg("plain"))) return false;

    const char *domain = doc["domain"] | "";
    if (domain[0] == '\0') return false;

    strncpy(out, domain, out_size - 1);
    out[out_size - 1] = '\0';

    return true;
}

static void api_send_lists()
{
    JsonDocument doc;
    JsonArray white = doc["whitelist"].to<JsonArray>();
    JsonArray black = doc["blacklist"].to<JsonArray>();

    for (int i = 0; i < lists_whitelist_count(); i++) {
        white.add(lists_whitelist_at(i));
    }

    for (int i = 0; i < lists_blacklist_count(); i++) {
        black.add(lists_blacklist_at(i));
    }

    String body;
    serializeJson(doc, body);
    server.send(200, "application/json", body);
}

static void api_lists() 
{
    api_send_lists();
}

static void api_whitelist_add()
{
    char domain[128];
    if (!api_read_domain(domain, sizeof(domain)) || !lists_whitelist_add(domain)) {
        server.send(400, "application/json", "{\"error\":\"bad domain\"}");

        return;
    }

    api_send_lists();
}

static void api_whitelist_delete()
{
    char domain[128];
    if (!api_read_domain(domain, sizeof(domain)) || !lists_whitelist_remove(domain)) {
        server.send(400, "application/json", "{\"error\":\"bad domain\"}");

        return;
    }

    api_send_lists();
}

static void api_blacklist_add()
{
    char domain[128];
    if (!api_read_domain(domain, sizeof(domain)) || !lists_blacklist_add(domain)) {
        server.send(400, "application/json", "{\"error\":\"bad domain\"}");

        return;
    }

    api_send_lists();
}

static void api_blacklist_delete()
{
    char domain[128];
    if (!api_read_domain(domain, sizeof(domain)) || !lists_blacklist_remove(domain)) {
        server.send(400, "application/json", "{\"error\":\"bad domain\"}");

        return;
    }

    api_send_lists();
}

static void api_status()
{
    uint32_t queries = stats_queries();
    uint32_t blocked = stats_blocked_count();
    uint32_t percent = 0;

    if (queries > 0) {
	percent = (blocked * 100) / queries;
    }

    JsonDocument doc;
    doc["queries"] = queries;
    doc["blocked"] = blocked;
    doc["percent"] = percent;

    char last[256];
    stats_last_blocked_copy(last, sizeof(last));
    doc["last_blocked"] = last;

    doc["paused"] = settings_paused();
    doc["uptime_s"] = millis() / 1000;
    doc["temp_c"] = temperatureRead();

    String body;
    serializeJson(doc, body);
    server.send(200, "application/json", body);
}

static void api_toggle()
{
    if (!setting_toggle()) {
        server.send(500, "application/json", "{\"error\":\"save failed\"}");

        return;
    }

    JsonDocument doc;
    doc["paused"] = settings_paused();

    String body;
    serializeJson(doc, body);
    server.send(200, "application/json", body);
}

bool api_begin()
{
    server.on("/api/status", HTTP_GET, api_status);
    server.on("/api/toggle", HTTP_POST, api_toggle);
    server.on("/api/lists", HTTP_GET, api_lists);
    server.on("/api/whitelist", HTTP_POST, api_whitelist_add);
    server.on("/api/whitelist", HTTP_DELETE, api_whitelist_delete);
    server.on("/api/blacklist", HTTP_POST, api_blacklist_add);
    server.on("/api/blacklist", HTTP_DELETE, api_blacklist_delete);
    server.on("/api/update", HTTP_POST, api_update);
    server.begin();
    Serial0.println("HTTP listen 80");

    return true;
}

void api_poll()
{
    server.handleClient();
}
