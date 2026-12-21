
#include "IPAddress.h"
#include "dns_packet.h"
#include "dns_server.h"
#include "match.h"
#include "config.h"
#include "settings.h"
#include "stats.h"
#include "ui.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <cstdint>

static const uint16_t DNS_PORT = 53;
static const uint16_t DNS_A = 1;
static const uint16_t DNS_AAAA = 28;
static const uint32_t UPSTREAM_TIMEOUT_MS = 1000;

static WiFiUDP listen_upd;
static WiFiUDP upstream_udp;

bool dns_server_begin()
{
    if (!listen_upd.begin(DNS_PORT)) {
        Serial0.println("DNS listen fail");

        return false;
    }

    upstream_udp.begin(5300);
    Serial0.println("DNS listen 53");

    return true;
}

static void dns_reply(IPAddress to, uint16_t port, const uint8_t *data, size_t len)
{
    if (len == 0) return;

    listen_upd.beginPacket(to, port);
    listen_upd.write(data, len);
    listen_upd.endPacket();
}

static bool dns_forward(const uint8_t *query, size_t query_len, uint8_t *reply, size_t reply_cap, size_t *reply_len)
{
    upstream_udp.beginPacket(settings_upstream(), DNS_PORT);
    upstream_udp.write(query, query_len);

    if (!upstream_udp.endPacket()) return false;

    uint32_t start = millis();
    while (millis() - start < UPSTREAM_TIMEOUT_MS) {
        int n = upstream_udp.parsePacket();
        if (n <= 0) {
            delay(1);
            continue;
        }

        if ((size_t) n > reply_cap) n = reply_cap;
        *reply_len = upstream_udp.read(reply, n);

        return *reply_len > 0;
    }

    return false;
}

void dns_server_poll() 
{
    int packet_len = listen_upd.parsePacket();
    if (packet_len <= 0) return;

    uint8_t query[512];
    if (packet_len > (int) sizeof(query)) packet_len = sizeof(query);

    int n = listen_upd.read(query, packet_len);
    IPAddress client = listen_upd.remoteIP();
    uint16_t client_port = listen_upd.remotePort();

    if (n < 12) return;

    DnsQuery parsed;
    if (!dns_parse_query(query, n, &parsed)) return;
    stats_query();

    uint8_t reply[512];
    size_t reply_len = 0;

    if (match_blocked(parsed.name) && parsed.qtype == DNS_A) {
        reply_len = dns_build_a(query, n, reply, sizeof(reply));
        Serial0.printf("block A %s\n", parsed.name);
        stats_blocked(parsed.name);
        ui_notify_blocked();
    } else if (match_blocked(parsed.name) && parsed.qtype == DNS_AAAA) {
        reply_len = dns_build_aaaa_empty(query, n, reply, sizeof(reply));
        Serial0.printf("block AAAA %s\n", parsed.name);
        stats_blocked(parsed.name);
        ui_notify_blocked();
    } else if (dns_forward(query, n, reply, sizeof(reply), &reply_len)) {
        Serial0.printf("forward %s\n", parsed.name);
    } else {
        reply_len = dns_build_servfail(query, n, reply, sizeof(reply));
        Serial0.printf("servfail %s\n", parsed.name);
        ui_notify_alarm();
    }

    dns_reply(client, client_port, reply, reply_len);
}
