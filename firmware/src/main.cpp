
#include "api.h"
#include "blocklist.h"
#include "lists.h"
#include "settings.h"
#include "wifi_setup.h"
#include "dns_packet.h"
#include "dns_server.h"
#include <WiFi.h>
#include <Arduino.h>

static void dns_self_test()
{
    DnsQuery q;
    if (!dns_parse_query(QUERY_GOOGLE, sizeof(QUERY_GOOGLE), &q)) {
        Serial0.println("DNS parse FAIL");

        return;
    }

    Serial0.printf("DNS name: %s\n", q.name);
    Serial0.printf("DNS type: %u\n", q.qtype);

    if (dns_parse_query(QUERY_GOOGLE, 10, &q)) {
        Serial0.println("DNS short buffer FAIL");

        return;
    }

    uint8_t resp[64];
    size_t n = dns_build_a(QUERY_GOOGLE, sizeof(QUERY_GOOGLE), resp, sizeof(resp));
    Serial0.printf("DNS A response: %u bytes\n", (unsigned) n);
}

void setup() {
    Serial0.begin(115200);
    delay(1500);

    dns_self_test();
    blocklist_open();
    lists_open();
    settings_open();
    Serial0.printf("doubleclick in list: %d\n", blocklist_contains(fnv1a64("doubleclick.net")));

    if (!wifi_connect()) return;
    wifi_sync_time();
    blocklist_update();
    dns_server_begin();
    api_begin();
    Serial0.println(WiFi.localIP());
}

void loop() {
    dns_server_poll();
    api_poll();
}
