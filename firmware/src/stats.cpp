
#include "stats.h"
#include <cstdint>
#include <cstring>

static uint32_t queries = 0;
static uint32_t blocked = 0;
static char last_blocked[256] = "";

void stats_query()
{
    queries++;
}

void stats_blocked(const char *name)
{
    blocked++;
    strncpy(last_blocked, name, sizeof(last_blocked) - 1);

    last_blocked[sizeof(last_blocked) - 1] = '\0';
}

uint32_t stats_queries()
{
    return queries;
}

uint32_t stats_blocked_count()
{
    return blocked;
}

const char *stats_last_blocked()
{
    return last_blocked;
}
