
#pragma once
#include <Arduino.h>
#include <cstdint>

void stats_begin();
void stats_query();
void stats_blocked(const char *name);
void stats_last_blocked_copy(char *out, size_t out_size);

uint32_t stats_queries();
uint32_t stats_blocked_count();
const char *stats_last_blocked();
