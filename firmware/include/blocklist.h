
#pragma once
#include <Arduino.h>
#include <cstdint>

bool blocklist_open();
bool blocklist_contains(uint64_t key);
bool blocklist_update();

uint32_t blocklist_count();
uint64_t fnv1a64(const char *name);
