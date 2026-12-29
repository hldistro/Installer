#ifndef INSTALLER_REGIONS_H
#define INSTALLER_REGIONS_H

#include <stdbool.h>
#include <stddef.h>

enum { REGION_LIMIT = 800, REGION_QUERY_SIZE = 128, REGION_VISIBLE = 6 };

typedef struct {
    char *name;
    char *code;
    int country;
} Region;

typedef struct {
    Region entries[REGION_LIMIT];
    int count;
    int matches[REGION_LIMIT];
    int match_count;
    int offset;
    int cursor;
    int selected;
    char query[REGION_QUERY_SIZE];
} RegionList;

bool regions_load(RegionList *list);
void regions_destroy(RegionList *list);
void regions_filter(RegionList *list, int country);

#endif
