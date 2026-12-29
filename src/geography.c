#include "geography.h"

#include <SDL3/SDL.h>

static cJSON *load_map(const char *name)
{
    char path[1024];
    const char *base = SDL_GetBasePath();
    char *data = NULL;
    if (base) {
        SDL_snprintf(path, sizeof(path), "%s../assets/design/%s", base, name);
        data = SDL_LoadFile(path, NULL);
    }
    if (!data) {
        SDL_snprintf(path, sizeof(path), "assets/design/%s", name);
        data = SDL_LoadFile(path, NULL);
    }
    if (!data) return NULL;
    cJSON *map = cJSON_Parse(data);
    SDL_free(data);
    return map;
}

void geography_init(Geography *geography)
{
    geography->countries = load_map("world-110m.geojson");
    geography->subdivisions = load_map("admin1.geojson");
}

void geography_destroy(Geography *geography)
{
    cJSON_Delete(geography->countries);
    cJSON_Delete(geography->subdivisions);
}

/* Keep consecutive points together when a ring crosses the antimeridian. */
static double longitude_delta(double value, double reference)
{
    double delta = value - reference;
    while (delta > 180) delta -= 360;
    while (delta < -180) delta += 360;
    return delta;
}

static bool in_ring(const cJSON *ring, double lat, double lon)
{
    int count = cJSON_GetArraySize(ring);
    if (count < 4) return false;
    bool inside = false;
    const cJSON *point = ring->child;
    const cJSON *first_x = cJSON_GetArrayItem(point, 0);
    const cJSON *first_y = cJSON_GetArrayItem(point, 1);
    if (!cJSON_IsNumber(first_x) || !cJSON_IsNumber(first_y)) return false;
    double prev_x = first_x->valuedouble;
    double prev_y = first_y->valuedouble;
    double query_x = prev_x + longitude_delta(lon, prev_x);
    for (point = point->next; point; point = point->next) {
        const cJSON *x = cJSON_GetArrayItem(point, 0);
        const cJSON *y = cJSON_GetArrayItem(point, 1);
        if (!cJSON_IsNumber(x) || !cJSON_IsNumber(y)) return false;
        double current_x = prev_x + longitude_delta(x->valuedouble, prev_x);
        double current_y = y->valuedouble;
        if ((current_y > lat) != (prev_y > lat) &&
            current_x + (lat - current_y) * (prev_x - current_x) / (prev_y - current_y) > query_x) {
            inside = !inside;
        }
        prev_x = current_x;
        prev_y = current_y;
    }
    return inside;
}

static bool in_polygon(const cJSON *polygon, double lat, double lon)
{
    const cJSON *outer = polygon ? polygon->child : NULL;
    if (!outer || !in_ring(outer, lat, lon)) return false;
    for (const cJSON *hole = outer->next; hole; hole = hole->next) {
        if (in_ring(hole, lat, lon)) return false;
    }
    return true;
}

static bool in_geometry(const cJSON *geometry, double lat, double lon)
{
    const cJSON *type = cJSON_GetObjectItemCaseSensitive(geometry, "type");
    const cJSON *coordinates = cJSON_GetObjectItemCaseSensitive(geometry, "coordinates");
    if (!cJSON_IsString(type) || !cJSON_IsArray(coordinates)) return false;
    if (SDL_strcmp(type->valuestring, "Polygon") == 0) return in_polygon(coordinates, lat, lon);
    if (SDL_strcmp(type->valuestring, "MultiPolygon") == 0) {
        for (const cJSON *polygon = coordinates->child; polygon; polygon = polygon->next) {
            if (in_polygon(polygon, lat, lon)) return true;
        }
    }
    return false;
}

GeographyMatch geography_find(const Geography *geography, const RegionList *regions,
                               double latitude, double longitude)
{
    const char *names[] = {"United States of America", "United Kingdom", "Russia",
                           "Germany", "France", "Spain", "China"};
    GeographyMatch result = {-1, -1};
    const cJSON *features = cJSON_GetObjectItemCaseSensitive(geography->countries, "features");
    const cJSON *feature;
    cJSON_ArrayForEach(feature, features) {
        const cJSON *properties = cJSON_GetObjectItemCaseSensitive(feature, "properties");
        const cJSON *name = cJSON_GetObjectItemCaseSensitive(properties, "name");
        if (!cJSON_IsString(name)) continue;
        for (int country = 0; country < 7; ++country) {
            if (SDL_strcmp(name->valuestring, names[country]) != 0) continue;
            if (in_geometry(cJSON_GetObjectItemCaseSensitive(feature, "geometry"), latitude, longitude)) {
                result.country = country;
                break;
            }
        }
        if (result.country >= 0) break;
    }
    if (result.country < 0) return result;
    features = cJSON_GetObjectItemCaseSensitive(geography->subdivisions, "features");
    cJSON_ArrayForEach(feature, features) {
        const cJSON *properties = cJSON_GetObjectItemCaseSensitive(feature, "properties");
        const cJSON *code = cJSON_GetObjectItemCaseSensitive(properties, "iso_3166_2");
        const cJSON *name = cJSON_GetObjectItemCaseSensitive(properties, "name");
        const cJSON *english_name = cJSON_GetObjectItemCaseSensitive(properties, "name_en");
        for (int i = 0; i < regions->count; ++i) {
            if (regions->entries[i].country != result.country) continue;
            bool matches_code = cJSON_IsString(code) &&
                                SDL_strcasecmp(code->valuestring, regions->entries[i].code) == 0;
            bool no_code = !cJSON_IsString(code) || SDL_strcmp(code->valuestring, "-99") == 0;
            bool matches_name = no_code &&
                ((cJSON_IsString(name) && SDL_strcasecmp(name->valuestring, regions->entries[i].name) == 0) ||
                 (cJSON_IsString(english_name) &&
                  SDL_strcasecmp(english_name->valuestring, regions->entries[i].name) == 0));
            if (!matches_code && !matches_name) continue;
            if (in_geometry(cJSON_GetObjectItemCaseSensitive(feature, "geometry"), latitude, longitude)) {
                result.region = i;
                return result;
            }
        }
    }
    return result;
}
