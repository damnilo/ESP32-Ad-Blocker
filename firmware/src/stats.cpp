
#include "stats.h"
#include "portmacro.h"
#include <cstdint>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

static uint32_t queries = 0;
static uint32_t blocked = 0;
static char last_blocked[256] = "";

static SemaphoreHandle_t stats_lock;
static char last_copy[256];

void stats_begin()
{
    stats_lock = xSemaphoreCreateMutex();
}

void stats_query()
{
    xSemaphoreTake(stats_lock, portMAX_DELAY);
    queries++;
    xSemaphoreGive(stats_lock);
}

void stats_blocked(const char *name)
{
    xSemaphoreTake(stats_lock, portMAX_DELAY);
    blocked++;
    strncpy(last_blocked, name, sizeof(last_blocked) - 1);

    last_blocked[sizeof(last_blocked) - 1] = '\0';
    xSemaphoreGive(stats_lock);
}

void stats_last_blocked_copy(char *out, size_t out_size)
{
    if (out_size == 0) return;

    xSemaphoreTake(stats_lock, portMAX_DELAY);
    strncpy(out, last_blocked, out_size - 1);
    out[out_size - 1] = '\0';
    xSemaphoreGive(stats_lock);
}

uint32_t stats_queries()
{
    xSemaphoreTake(stats_lock, portMAX_DELAY);
    uint32_t value = queries;
    xSemaphoreGive(stats_lock);

    return value;
}

uint32_t stats_blocked_count()
{
    xSemaphoreTake(stats_lock, portMAX_DELAY);
    uint32_t value = blocked;
    xSemaphoreGive(stats_lock);

    return value;
}

const char *stats_last_blocked()
{
    return last_blocked;
}
