
#pragma once
#include <Arduino.h>

bool lists_open();

int lists_whitelist_count();
const char *lists_whitelist_at(int i);
bool lists_whitelist_has(const char *name);
bool lists_whitelist_add(const char *name);
bool lists_whitelist_remove(const char *name);

int lists_blacklist_count();
const char *lists_blacklist_at(int i);
bool lists_blacklist_has(const char *name);
bool lists_blacklist_add(const char *name);
bool lists_blacklist_remove(const char *name);
