#include "globe.h"
#include "localization/en/strings.h"

#include <SDL3_image/SDL_image.h>

/* Colors in the source map are replaced at load time. */
static const SDL_Color ocean_color = {35, 145, 198, 255};
static const SDL_Color land_color = {163, 220, 130, 255};
static const SDL_Color border_color = {57, 123, 86, 255};

bool globe_init(GlobeRenderer *globe, SDL_Renderer *renderer)
{
    char path[1024];
    const char *base = SDL_GetBasePath();
    SDL_Surface *image = NULL;
    if (base) {
        SDL_snprintf(path, sizeof(path), "%s../assets/design/globe-map.png", base);
        image = IMG_Load(path);
    }
    if (!image) image = IMG_Load("assets/design/globe-map.png");
    if (!image) return false;
    SDL_Surface *map = SDL_ConvertSurface(image, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(image);
    if (!map) return false;

    for (int y = 0; y < map->h; ++y) {
        Uint8 *row = (Uint8 *)map->pixels + y * map->pitch;
        for (int x = 0; x < map->w; ++x) {
            Uint8 *pixel = row + x * 4;
            SDL_Color color = border_color;
            if (pixel[0] == 73 && pixel[1] == 142 && pixel[2] == 163) {
                color = ocean_color;
            } else if (pixel[0] == 178 && pixel[1] == 207 && pixel[2] == 181) {
                color = land_color;
            }
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
        }
    }

    globe->texture = SDL_CreateTextureFromSurface(renderer, map);
    SDL_DestroySurface(map);
    int point_count = (GLOBE_LAT_STEPS + 1) * (GLOBE_LON_STEPS + 1);
    globe->points = SDL_malloc(point_count * sizeof(*globe->points));
    globe->projected = SDL_malloc(point_count * sizeof(*globe->projected));
    globe->vertices = SDL_malloc(GLOBE_LAT_STEPS * GLOBE_LON_STEPS * 12 * sizeof(*globe->vertices));
    if (!globe->texture || !globe->points || !globe->projected || !globe->vertices) return false;
    for (int row = 0; row <= GLOBE_LAT_STEPS; ++row) {
        float v = (float)row / GLOBE_LAT_STEPS;
        float lat = SDL_PI_F * (0.5f - v);
        for (int col = 0; col <= GLOBE_LON_STEPS; ++col) {
            float u = (float)col / GLOBE_LON_STEPS;
            float lon = (u - 0.5f) * 2 * SDL_PI_F;
            int index = row * (GLOBE_LON_STEPS + 1) + col;
            globe->points[index] = (GlobePoint){
                SDL_cosf(lat) * SDL_sinf(lon), SDL_sinf(lat), SDL_cosf(lat) * SDL_cosf(lon), u, v
            };
        }
    }
    return SDL_SetTextureBlendMode(globe->texture, SDL_BLENDMODE_BLEND) &&
           SDL_SetTextureScaleMode(globe->texture, SDL_SCALEMODE_LINEAR);
}

void globe_destroy(GlobeRenderer *globe)
{
    SDL_DestroyTexture(globe->texture);
    SDL_free(globe->points);
    SDL_free(globe->projected);
    SDL_free(globe->vertices);
}

bool globe_contains(Clay_BoundingBox box, float x, float y)
{
    float dx = (x - box.x) / box.width * 2 - 1;
    float dy = (y - box.y) / box.height * 2 - 1;
    return dx * dx + dy * dy <= 1;
}

void globe_select(GlobeState *state, Clay_BoundingBox box, float x, float y)
{
    float nx = (x - box.x) / box.width * 2 - 1;
    float ny = 1 - (y - box.y) / box.height * 2;
    float r2 = nx * nx + ny * ny;
    if (r2 > 1) return;
    float nz = SDL_sqrtf(SDL_max(0, 1 - r2));
    float sin_tilt = SDL_sinf(state->latitude);
    float cos_tilt = SDL_cosf(state->latitude);
    float lat = SDL_asinf(SDL_clamp(ny * cos_tilt + nz * sin_tilt, -1.0f, 1.0f));
    float lon = state->longitude + SDL_atan2f(nx, nz * cos_tilt - ny * sin_tilt);
    lon = SDL_atan2f(SDL_sinf(lon), SDL_cosf(lon));
    state->selected = true;
    state->selected_latitude = lat;
    state->selected_longitude = lon;
    SDL_snprintf(state->location, sizeof(state->location), L_GLOBE_COORDINATES,
                 lat * 180.0f / SDL_PI_F, lon * 180.0f / SDL_PI_F);
}

static bool draw_marker(SDL_Renderer *renderer, Clay_BoundingBox box, const GlobeState *state, float opacity)
{
    if (!state->selected) return true;
    float dl = state->selected_longitude - state->longitude;
    float cos_lat = SDL_cosf(state->selected_latitude);
    float sin_lat = SDL_sinf(state->selected_latitude);
    float sin_tilt = SDL_sinf(state->latitude);
    float cos_tilt = SDL_cosf(state->latitude);
    float x = cos_lat * SDL_sinf(dl);
    float y = sin_lat * cos_tilt - cos_lat * SDL_cosf(dl) * sin_tilt;
    float z = sin_lat * sin_tilt + cos_lat * SDL_cosf(dl) * cos_tilt;
    if (z <= 0) return true;
    float cx = box.x + box.width * (x + 1) * 0.5f;
    float cy = box.y + box.height * (1 - y) * 0.5f;
    SDL_Vertex vertices[22];
    int indices[60];
    vertices[0] = (SDL_Vertex){.position = {cx, cy}, .color = {0, 0.5f, 0.5f, opacity}};
    for (int i = 0; i <= 20; ++i) {
        float angle = 2 * SDL_PI_F * i / 20;
        vertices[i + 1] = (SDL_Vertex){
            .position = {cx + 6 * SDL_cosf(angle), cy + 6 * SDL_sinf(angle)},
            .color = {0, 0.5f, 0.5f, opacity},
        };
        if (i < 20) {
            indices[i * 3] = 0;
            indices[i * 3 + 1] = i + 1;
            indices[i * 3 + 2] = i + 2;
        }
    }
    return SDL_RenderGeometry(renderer, NULL, vertices, 22, indices, 60);
}

static GlobePoint interpolate_horizon(GlobePoint from, GlobePoint to)
{
    float t = from.z / (from.z - to.z);
    return (GlobePoint){
        from.x + t * (to.x - from.x),
        from.y + t * (to.y - from.y),
        0,
        from.u + t * (to.u - from.u),
        from.v + t * (to.v - from.v),
    };
}

static SDL_Vertex globe_vertex(GlobePoint point, Clay_BoundingBox box, float opacity)
{
    float light = SDL_clamp(0.65f + 0.35f * (point.z * 0.85f - point.x * 0.25f + point.y * 0.2f),
                             0.45f, 1.0f);
    return (SDL_Vertex){
        .position = {box.x + box.width * (point.x + 1) * 0.5f,
                     box.y + box.height * (1 - point.y) * 0.5f},
        .color = {light, light, light, opacity},
        .tex_coord = {point.u, point.v},
    };
}

bool globe_draw(GlobeRenderer *globe, SDL_Renderer *renderer, Clay_BoundingBox box,
                const GlobeState *state, float opacity)
{
    float sin_lon = SDL_sinf(state->longitude);
    float cos_lon = SDL_cosf(state->longitude);
    float sin_tilt = SDL_sinf(state->latitude);
    float cos_tilt = SDL_cosf(state->latitude);
    int point_count = (GLOBE_LAT_STEPS + 1) * (GLOBE_LON_STEPS + 1);
    for (int i = 0; i < point_count; ++i) {
        GlobePoint source = globe->points[i];
        float depth = source.z * cos_lon + source.x * sin_lon;
        globe->projected[i] = (GlobePoint){
            source.x * cos_lon - source.z * sin_lon,
            source.y * cos_tilt - depth * sin_tilt,
            source.y * sin_tilt + depth * cos_tilt,
            source.u, source.v,
        };
    }

    int vertex_count = 0;
    for (int row = 0; row < GLOBE_LAT_STEPS; ++row) {
        for (int col = 0; col < GLOBE_LON_STEPS; ++col) {
            int index = row * (GLOBE_LON_STEPS + 1) + col;
            GlobePoint corners[] = {
                globe->projected[index], globe->projected[index + 1],
                globe->projected[index + GLOBE_LON_STEPS + 2],
                globe->projected[index + GLOBE_LON_STEPS + 1],
            };
            GlobePoint visible[8];
            int count = 0;
            for (int i = 0; i < 4; ++i) {
                GlobePoint current = corners[i];
                GlobePoint next = corners[(i + 1) % 4];
                if (current.z >= 0) visible[count++] = current;
                if ((current.z >= 0) != (next.z >= 0)) {
                    visible[count++] = interpolate_horizon(current, next);
                }
            }
            for (int i = 1; i + 1 < count; ++i) {
                globe->vertices[vertex_count++] = globe_vertex(visible[0], box, opacity);
                globe->vertices[vertex_count++] = globe_vertex(visible[i], box, opacity);
                globe->vertices[vertex_count++] = globe_vertex(visible[i + 1], box, opacity);
            }
        }
    }
    return SDL_RenderGeometry(renderer, globe->texture, globe->vertices, vertex_count, NULL, 0) &&
           draw_marker(renderer, box, state, opacity);
}
