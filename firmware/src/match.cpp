
#include "match.h"
#include "blocklist.h"
#include "lists.h"
#include "settings.h"
#include <cstring>

static const char *BLOCKED[] = {
    "doubleclick.net",
    "googlesyndication.com"
};

static const int BLOCKED_COUNT = 2;

bool match_blocked(const char *name)
{
    if (settings_paused()) return false;

    const char *part = name;

    while (part != 0 && part[0] != '\0') {
        if (lists_whitelist_has(part)) return false;

        const char *dot = strchr(part, '.');
        if (dot == 0) break;

        part = dot + 1;
    }

    part = name;

    while (part != 0 && part[0] != '\0') {
        if (lists_blacklist_has(part)) return true;

        if (blocklist_count() == 0) {
            for (int i = 0; i < BLOCKED_COUNT; i++) {
                if (strcmp(part, BLOCKED[i]) == 0) return true;
            } 
        } else if (blocklist_contains(fnv1a64(part))) {
            return true;
        }

        const char *dot = strchr(part, '.');
        if (dot == 0) break;

        part = dot + 1;
    }	

    return false;
}
