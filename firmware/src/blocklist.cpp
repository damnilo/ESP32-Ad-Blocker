
#include "blocklist.h"
#include "HardwareSerial.h"
#include "settings.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <cstdint>

static uint64_t *table = 0;
static uint32_t count = 0;

static const uint64_t FNV_OFFSET = 14695981039346656037ULL;
static const uint64_t FNV_PRIME = 1099511628211ULL;

static bool blocklist_load()
{
    if (table != 0) {
        free(table);
        table = 0;
        count = 0;
    }

    File f = LittleFS.open("/blocklist.bin", "r");
    if (!f) {
        Serial0.println("blocklist.bin missing");

        return false;
    }

    size_t bytes = f.size();
    if (bytes == 0 || (bytes % 8) != 0) {
        Serial0.println("blocklist.bin size bad");
        f.close();

        return false;
    }

    count = bytes / 8;
    table = (uint64_t *) ps_malloc(bytes);
    if (table == 0) {
        Serial0.println("ps_malloc fail");
        count = 0;
        f.close();

        return false;
    }

    size_t got = f.read((uint8_t *) table, bytes);
    f.close();
    if (got != bytes) {
        Serial0.println("blocklist read short");
        free(table);
        table = 0;
        count = 0;

        return false;
    }

    Serial0.printf("blocklist %lu domains\n", count);

    return true;
}

uint64_t fnv1a64(const char *name)
{
    uint64_t h = FNV_OFFSET;

    while (*name) {
        h ^= (uint8_t) (*name);
        h *= FNV_PRIME;

        name++;
    }

    return h;
}

bool blocklist_open()
{
    if (!LittleFS.begin(false, "/littlefs", 10, "spiffs")) {
        Serial0.println("LittleFS mount fail");

        return false;
    }

    return blocklist_load();
}

bool blocklist_update()
{
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.setTimeout(30000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    if (!http.begin(client, settings_list_url())) {
        Serial0.println("update begin fail");

        return false;
    }

    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        Serial0.printf("update http %d\n", code);
        http.end();

        return false;
    }

    File tmp = LittleFS.open("/blocklist.tmp", "w");
    if (!tmp) {
        Serial0.println("update tmp fail");
        http.end();

        return false;
    }

    int written = http.writeToStream(&tmp);
    tmp.close();
    http.end();

    if (written <= 0 || (written % 8) != 0) {
        LittleFS.remove("/blocklist.tmp");
        Serial0.printf("update sizez bad %d\n", written);

        return false;
    }

    Serial0.printf("update bytes %d\n", written);

    LittleFS.remove("/blocklist.bak");

    if (LittleFS.exists("/blocklist.bin")) {
        if (!LittleFS.rename("/blocklist.bin", "/blocklist.bak")) {
            LittleFS.remove("/blocklist.tmp");
            Serial0.println("update backup fail");

            return false;
        }
    }

    if (!LittleFS.rename("/blocklist.tmp", "/blocklist.bin")) {
        LittleFS.rename("/blocklist.bak", "/blocklist.bin");
        Serial0.println("update rename fail");

        return false;
    }

    LittleFS.remove("/blocklist.bak");

    if (!blocklist_load()) {
        Serial0.println("update reload fail");

        return false;
    }

    return true;

    return true;
}

bool blocklist_contains(uint64_t key)
{
    if (table == 0 || count == 0) return false;

    uint32_t lo = 0;
    uint32_t hi = count;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        uint64_t v = table[mid];

        if (v == key) return true;
        if (v < key) lo = mid + 1;
        else hi = mid;
    }

    return false;
}

uint32_t blocklist_count() 
{
    return count;
}

