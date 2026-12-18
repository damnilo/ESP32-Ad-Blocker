
#pragma once
#include <Arduino.h>

static const uint8_t QUERY_GOOGLE[] = {
    0x12, 0x34,
    0x01, 0x00,
    0x00, 0x01,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x06, 'g', 'o', 'o', 'g', 'l', 'e',
    0x03, 'c', 'o', 'm',
    0x00,
    0x00, 0x01,
    0x00, 0x01
};

struct DnsQuery {
    uint16_t id;
    char name[256];
    uint16_t qtype;
    uint16_t qclass;
    size_t question_end;
};

bool dns_parse_query(const uint8_t *buf, size_t len, DnsQuery *out);

size_t dns_build_a(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap);
size_t dns_build_aaaa_empty(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap);
size_t dns_build_servfail(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap);
