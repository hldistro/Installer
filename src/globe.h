#ifndef INSTALLER_GLOBE_H
#define INSTALLER_GLOBE_H

#include <SDL3/SDL.h>
#include <clay.h>

typedef struct {
    float longitude, latitude;
    float selected_longitude, selected_latitude;
    bool selected, dragging, moved;
    float start_x, start_y, last_x, last_y;
    char location[80];
} GlobeState;

enum { GLOBE_LAT_STEPS = 48, GLOBE_LON_STEPS = 96 };

typedef struct {
    float x, y, z, u, v;
} GlobePoint;

typedef struct {
    SDL_Texture *texture;
    GlobePoint *points;
    GlobePoint *projected;
    SDL_Vertex *vertices;
} GlobeRenderer;

bool globe_init(GlobeRenderer *globe, SDL_Renderer *renderer);
void globe_destroy(GlobeRenderer *globe);
bool globe_draw(GlobeRenderer *globe, SDL_Renderer *renderer, Clay_BoundingBox box,
                const GlobeState *state, float opacity);
bool globe_contains(Clay_BoundingBox box, float x, float y);
void globe_select(GlobeState *state, Clay_BoundingBox box, float x, float y);

#endif
