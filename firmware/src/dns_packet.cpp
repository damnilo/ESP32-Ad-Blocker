
#include "dns_packet.h"
#include <cstdint>

static uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t) ((p[0] << 8) | p[1]);
}

static void write_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t) (v >> 8);
    p[1] = (uint8_t) (v & 0xff);
}

static bool dns_read_header(const uint8_t *buf, size_t len, DnsQuery *out)
{
    if (len < 12) return false;

    out->id = read_u16(buf);
    uint16_t flags = read_u16(buf + 2);
    uint16_t qdcount = read_u16(buf + 4);

    if ((flags & 0x8000) != 0) return false;
    if (qdcount != 1) return false;

    return true;
}

static bool dns_read_qname(const uint8_t *buf, size_t len, size_t *offset, char *name, size_t name_cap)
{
    size_t at = *offset;
    size_t n = 0;

    while (1) {
	if (at >= len) return false;
	uint8_t lab = buf[at];

	if (lab == 0) {
	    at++;
	    break;
	}

	if ((lab & 0xC0) == 0xC0) return false;
	if (lab > 63) return false;
	at++;

	if (at + lab > len) return false;
	if (n != 0) {
	    if (n + 1 >= name_cap) return false;
	    name[n++] = '.';
	}
	if (n + lab >= name_cap) return false;

	for (uint8_t i = 0; i < lab; i++) {
	    char c = (char) buf[at + i];
	    if (c >= 'A' && c <= 'Z') c = (char) (c - 'A' + 'a');

	    name[n++] = c;
	}

	at += lab;
    }

    if (n == 0 || n >= name_cap) return false;
    name[n] = '\0';

    *offset = at;

    return true;
}

static bool dns_read_qtype(const uint8_t *buf, size_t len, size_t *offset, uint16_t *qtype, uint16_t *qclass)
{
    if (*offset + 4 > len) return false;

    *qtype = read_u16(buf + *offset);
    *qclass = read_u16(buf + *offset + 2);

    *offset += 4;

    if (*qclass != 1) return false;

    return true;
}

bool dns_parse_query(const uint8_t *buf, size_t len, DnsQuery *out)
{
    if (!dns_read_header(buf,  len, out)) return false;

    size_t offset = 12;

    if (!dns_read_qname(buf,  len, &offset, out->name, sizeof(out->name))) {
	return false;
    }
    if (!dns_read_qtype(buf, len, &offset, &out->qtype, &out->qclass)) {
	return false;
    }

    out->question_end = offset;

    return true;
}

static size_t copy_question(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap, size_t *question_end) 
{
    DnsQuery q;
    if (!dns_parse_query(query, query_len, &q)) return 0;
    if (q.question_end > out_cap) return 0;

    memcpy(out, query, q.question_end);
    *question_end = q.question_end;

    return q.question_end;
}

static void mark_response(uint8_t *out, uint16_t rcode, uint16_t ancount)
{
    uint16_t flags = read_u16(out + 2);
    flags |= 0x8400;
    flags = (uint16_t) ((flags & ~0x000F) | (rcode & 0x000F));
    write_u16(out + 2, flags);
    write_u16(out + 6, ancount);
}

size_t dns_build_a(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap) 
{
    size_t end = 0;
    if (copy_question(query, query_len, out, out_cap, &end) == 0) return 0;
    if (end + 16 > out_cap) return 0;

    mark_response(out, 0, 1);

    out[end + 0] = 0xC0;
    out[end + 1] = 0x0C;
    write_u16(out + end + 2, 1);
    write_u16(out + end + 4, 1);
    out[end + 6] = 0;
    out[end + 7] = 0;
    out[end + 8] = 0;
    out[end + 9] = 60;
    write_u16(out + end + 10, 4);
    out[end + 12] = 0;
    out[end + 13] = 0;
    out[end + 14] = 0;
    out[end + 15] = 0;

    return end + 16;
}

size_t dns_build_aaaa_empty(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap)
{
    size_t end = 0;
    if (copy_question(query, query_len, out, out_cap, &end) == 0) return 0;

    mark_response(out, 0, 0);

    return end;
}

size_t dns_build_servfail(const uint8_t *query, size_t query_len, uint8_t *out, size_t out_cap)
{
    size_t end = 0;
    if (copy_question(query, query_len, out, out_cap, &end) == 0) return 0;

    mark_response(out, 2, 0);

    return end;
}
