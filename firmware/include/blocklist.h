
#pragma once
#include <Arduino.h>
#include <cstdint>

bool blocklist_open();
bool blocklist_contains(uint64_t key);

uint32_t blocklist_count();
uint64_t fnv1a64(const char *name);
