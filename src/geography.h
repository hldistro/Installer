#ifndef INSTALLER_GEOGRAPHY_H
#define INSTALLER_GEOGRAPHY_H

#include <cjson/cJSON.h>
#include "regions.h"

typedef struct {
    cJSON *countries;
    cJSON *subdivisions;
} Geography;

typedef struct {
    int country;
    int region;
} GeographyMatch;

void geography_init(Geography *geography);
void geography_destroy(Geography *geography);
GeographyMatch geography_find(const Geography *geography, const RegionList *regions,
                               double latitude, double longitude);

#endif
