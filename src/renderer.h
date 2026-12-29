#ifndef INSTALLER_RENDERER_H
#define INSTALLER_RENDERER_H

#include "installer_ui.h"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

typedef struct {
    SDL_Renderer *renderer;
    TTF_TextEngine *text_engine;
    TTF_Font *fonts[INSTALLER_FONT_COUNT];
    SDL_Texture *background;
    int background_width;
    int background_height;
    float font_scale;
    SDL_Texture *canvas;
    SDL_Texture *icons[INSTALLER_ICON_COUNT];
    int canvas_scale;
    GlobeRenderer globe;
} InstallerRenderer;

bool installer_renderer_init(InstallerRenderer *view, SDL_Renderer *renderer);
bool installer_renderer_update_scale(InstallerRenderer *view);
void installer_renderer_destroy(InstallerRenderer *view);
bool installer_renderer_draw(InstallerRenderer *view, Clay_RenderCommandArray commands,
                             float background_offset, float content_opacity, const GlobeState *globe);

#endif
