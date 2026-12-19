
#pragma once
#include <Arduino.h>
#include <IPAddress.h>

bool settings_open();
bool settings_paused();
bool setting_toggle();

IPAddress settings_upstream();
const char *settings_list_url();
