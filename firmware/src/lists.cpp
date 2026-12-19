
#include "lists.h"
#include <LittleFS.h>
#include <cstring>

static const int LIST_MAX = 64;
static const int MAX_NAME = 128;

static char whitelist[LIST_MAX][MAX_NAME];
static int whitelist_count = 0;

static char blacklist[LIST_MAX][MAX_NAME];
static int blacklist_count = 0;

static bool normalize_name(const char *in, char *out)
{
    if (in == 0 || in[0] == '\0') return false;

    size_t n = strlen(in);
    if (n >= MAX_NAME) return false;

    for (size_t i = 0; i < n; i++) {
        char c = in[i];
        if (c == ' ' || c == '/') return false;
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';

        out[i] = c;
    }

    out[n] = '\0';

    return true;
}

static bool save_list(const char *path, char table[][MAX_NAME], int count)
{
    File f = LittleFS.open(path, "w");
    if (!f) {
        Serial0.printf("%s write fail\n", path);

        return false;
    }

    for (int i = 0; i < count; i++) {
        f.println(table[i]);
    }

    f.close();

    return true;
}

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

static bool list_add(const char *path, char table[][MAX_NAME], int *count, const char *name)
{
    char clean[MAX_NAME];
    if (!normalize_name(name, clean)) return false;
    if (list_has(table, *count, clean)) return true;
    if (*count >= LIST_MAX) return false;

    strncpy(table[*count], clean, MAX_NAME - 1);
    table[*count][MAX_NAME - 1] = '\0';
    *count += 1;

    if (!save_list(path, table, *count)) {
        *count -= 1;

        return false;
    }

    return true;
}

static bool list_remove(const char *path, char table[][MAX_NAME], int *count, const char *name)
{
    char clean[MAX_NAME];
    if (!normalize_name(name, clean)) return false;

    int found = -1;
    for (int i = 0; i < *count; i++) {
        if (strcmp(table[i], clean) == 0) found = i;
    }

    if (found < 0) return false;

    for (int i = found; i < *count - 1; i++) {
        strcpy(table[i], table[i+1]);
    }

    *count -= 1;

    if (!save_list(path, table, *count)) {
        load_list(path, table, count);

        return false;
    }

    return true;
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

int lists_whitelist_count()
{
    return whitelist_count;
}

const char *lists_whitelist_at(int i)
{
    if (i < 0 || i >= whitelist_count) return "";

    return whitelist[i];
}

bool lists_whitelist_has(const char *name)
{
    return list_has(whitelist, whitelist_count, name);
}

bool lists_whitelist_add(const char *name)
{
    return list_add("/whitelist.txt", whitelist, &whitelist_count, name);
}

bool lists_whitelist_remove(const char *name)
{
    return list_remove("/whitelist.txt", whitelist, &whitelist_count, name);
}

int lists_blacklist_count()
{
    return blacklist_count;
}

const char *lists_blacklist_at(int i)
{
    if (i < 0 || i >= blacklist_count) return "";

    return blacklist[i];
}

bool lists_blacklist_has(const char *name)
{
    return list_has(blacklist, blacklist_count, name);
}

bool lists_blacklist_add(const char *name)
{
    return list_add("/blacklist.txt", blacklist, &blacklist_count, name);
}

bool lists_blacklist_remove(const char *name)
{
    return list_remove("/blacklist.txt", blacklist, &blacklist_count, name);
}
