
#include "lists.h"
#include <LittleFS.h>
#include <cstring>

static const int LIST_MAX = 64;
static const int MAX_NAME = 128;

static char whitelist[LIST_MAX][MAX_NAME];
static int whitelist_count = 0;

static char blacklist[LIST_MAX][MAX_NAME];
static int blacklist_count = 0;

static bool list_has(char table[][MAX_NAME], int n, const char *name)
{
    for (int i = 0; i < n; i++) {
	if (strcmp(table[i], name) == 0) return true;
    }

    return false;
}

static void load_list(const char *path, char table[][MAX_NAME], int *out_count)
{
    *out_count = 0;

    File f = LittleFS.open(path, "r");
    if (!f) {
	Serial0.printf("%s missing\n", path);
	return;
    }

    while (f.available() && *out_count < LIST_MAX) {
	char line[MAX_NAME];
	int n = f.readBytesUntil('\n', line, MAX_NAME - 1);
	line[n] = '\0';

	if (n > 0 && line[n - 1] == '\r') {
	    line[n - 1] = '\0';
	}
	if (line[0] == '\0' || line[0] == '#') continue;

	for (char *p = line; *p != '\0'; p++) {
	    if (*p >= 'A' && *p <= 'Z') *p = *p - 'A' + 'a';
	}

	strncpy(table[*out_count], line, MAX_NAME - 1);
	table[*out_count][MAX_NAME - 1] = '\0';
	*out_count += 1;
    }

    f.close();

    Serial0.printf("%s %d\n", path, *out_count);
}

bool lists_open()
{
    if (!LittleFS.begin(false, "/littlefs", 10, "spiffs")) {
	Serial0.println("LittleFS mount fail");

	return false;
    }

    load_list("/whitelist.txt", whitelist, &whitelist_count);
    load_list("/blacklist.txt", blacklist, &blacklist_count);

    return true;
}

bool lists_whitelist_has(const char *name)
{
    return list_has(whitelist, whitelist_count, name);
}

bool lists_blacklist_has(const char *name)
{
    return list_has(blacklist, blacklist_count, name);
}
