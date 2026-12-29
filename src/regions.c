#include "regions.h"

#include <SDL3/SDL.h>
#include <cjson/cJSON.h>
#include <utf8proc.h>
#include <stdlib.h>

bool regions_load(RegionList *list)
{
    const char *codes[] = {"US", "GB", "RU", "DE", "FR", "ES", "CN"};
    char *file = SDL_LoadFile("/usr/share/iso-codes/json/iso_3166-2.json", NULL);
    if (!file) {
        return SDL_SetError("Cannot load ISO 3166-2 data. Install the iso-codes package.");
    }
    cJSON *document = cJSON_Parse(file);
    SDL_free(file);
    cJSON *items = cJSON_GetObjectItemCaseSensitive(document, "3166-2");
    if (!cJSON_IsArray(items)) {
        cJSON_Delete(document);
        return SDL_SetError("Invalid iso-codes subdivision data");
    }
    cJSON *item;
    cJSON_ArrayForEach(item, items) {
        const cJSON *code = cJSON_GetObjectItemCaseSensitive(item, "code");
        const cJSON *name = cJSON_GetObjectItemCaseSensitive(item, "name");
        if (!cJSON_IsString(code) || !cJSON_IsString(name) || SDL_strlen(code->valuestring) < 3) continue;
        for (int country = 0; country < 7; ++country) {
            if (SDL_strncmp(code->valuestring, codes[country], 2) != 0 || code->valuestring[2] != '-') continue;
            if (list->count >= REGION_LIMIT) {
                cJSON_Delete(document);
                return SDL_SetError("Too many subdivisions in iso-codes data");
            }
            char *copy = SDL_strdup(name->valuestring);
            char *code_copy = SDL_strdup(code->valuestring);
            if (!copy || !code_copy) {
                SDL_free(copy);
                SDL_free(code_copy);
                cJSON_Delete(document);
                return false;
            }
            list->entries[list->count++] = (Region){copy, code_copy, country};
            break;
        }
    }
    cJSON_Delete(document);
    list->selected = -1;
    regions_filter(list, 0);
    return true;
}

void regions_destroy(RegionList *list)
{
    for (int i = 0; i < list->count; ++i) {
        SDL_free(list->entries[i].name);
        SDL_free(list->entries[i].code);
    }
}

void regions_filter(RegionList *list, int country)
{
    utf8proc_uint8_t *query = utf8proc_NFKC_Casefold((const utf8proc_uint8_t *)list->query);
    list->match_count = 0;
    list->offset = 0;
    list->cursor = 0;
    for (int i = 0; i < list->count; ++i) {
        if (list->entries[i].country != country) continue;
        utf8proc_uint8_t *name = utf8proc_NFKC_Casefold((const utf8proc_uint8_t *)list->entries[i].name);
        if (name && query && SDL_strstr((const char *)name, (const char *)query)) {
            list->matches[list->match_count++] = i;
        }
        free(name);
    }
    free(query);
}
