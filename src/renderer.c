#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#define CLAY_IMPLEMENTATION
#include <clay.h>
#pragma GCC diagnostic pop

#include "renderer.h"
#include "design_icons.h"

#include <fontconfig/fontconfig.h>
#include <SDL3_image/SDL_image.h>

static Clay_Dimensions measure_text(Clay_StringSlice text, Clay_TextElementConfig *config, void *data)
{
    InstallerRenderer *view = data;
    TTF_Font *font = view->fonts[config->fontId];
    int width = 0;
    int height = TTF_GetFontHeight(font);
    if (text.length > 0) {
        TTF_GetStringSize(font, text.chars, (size_t)text.length, &width, NULL);
    }
    return (Clay_Dimensions){width / view->font_scale, height / view->font_scale};
}

bool installer_renderer_init(InstallerRenderer *view, SDL_Renderer *renderer)
{
    view->renderer = renderer;
    view->font_scale = 1.0f;
    if (!FcInit()) {
        return SDL_SetError("Fontconfig could not load the system fonts");
    }

    FcPattern *query = FcNameParse((const FcChar8 *)"Google Sans Display:style=Regular");
    if (!query) {
        return SDL_SetError("Could not create a system font query");
    }
    FcConfigSubstitute(NULL, query, FcMatchPattern);
    FcDefaultSubstitute(query);
    FcResult result;
    FcPattern *match = FcFontMatch(NULL, query, &result);
    FcPatternDestroy(query);
    FcChar8 *filename;
    FcChar8 *family;
    if (!match || FcPatternGetString(match, FC_FAMILY, 0, &family) != FcResultMatch ||
        FcStrCmpIgnoreCase(family, (const FcChar8 *)"Google Sans Display") != 0 ||
        FcPatternGetString(match, FC_FILE, 0, &filename) != FcResultMatch) {
        if (match) {
            FcPatternDestroy(match);
        }
        return SDL_SetError("Google Sans Display is not installed");
    }
    view->fonts[INSTALLER_BODY_FONT] = TTF_OpenFont((const char *)filename, INSTALLER_BODY_SIZE);
    view->fonts[INSTALLER_TITLE_FONT] = TTF_OpenFont((const char *)filename, INSTALLER_TITLE_SIZE);
    view->fonts[INSTALLER_LOGO_FONT] = TTF_OpenFont((const char *)filename, INSTALLER_LOGO_SIZE);
    view->fonts[INSTALLER_SMALL_FONT] = TTF_OpenFont((const char *)filename, INSTALLER_SMALL_SIZE);
    FcPatternDestroy(match);
    if (!view->fonts[INSTALLER_BODY_FONT] || !view->fonts[INSTALLER_TITLE_FONT] ||
        !view->fonts[INSTALLER_LOGO_FONT] || !view->fonts[INSTALLER_SMALL_FONT]) {
        return false;
    }
    TTF_SetFontStyle(view->fonts[INSTALLER_LOGO_FONT], TTF_STYLE_BOLD);

    view->text_engine = TTF_CreateRendererTextEngine(renderer);
    if (!view->text_engine) {
        return false;
    }
    Clay_SetMeasureTextFunction(measure_text, view);
    return globe_init(&view->globe, renderer);
}

bool installer_renderer_update_scale(InstallerRenderer *view)
{
    int width, height;
    if (!SDL_GetRenderOutputSize(view->renderer, &width, &height)) {
        return false;
    }
    int scale = (int)SDL_ceilf(SDL_max(1.0f, SDL_min((float)width / INSTALLER_WIDTH,
                                                    (float)height / INSTALLER_HEIGHT)) * 2.0f);
    scale = SDL_min(scale, 4);
    if (SDL_fabsf(scale - view->font_scale) < 0.01f) {
        return true;
    }
    SDL_Texture *canvas = SDL_CreateTexture(view->renderer, SDL_PIXELFORMAT_RGBA8888,
                                             SDL_TEXTUREACCESS_TARGET,
                                             INSTALLER_WIDTH * scale, INSTALLER_HEIGHT * scale);
    if (!canvas) {
        return false;
    }
    SDL_SetTextureScaleMode(canvas, SDL_SCALEMODE_LINEAR);
    const char *sources[] = {icon_logo, icon_wifi, icon_flag, icon_chevron, icon_flag_uk, icon_flag_ru,
                             icon_flag_de, icon_flag_fr, icon_flag_es, icon_flag_cn};
    const int icon_width[] = {32, 26, 19, 9, 19, 19, 19, 19, 19, 19};
    const int icon_height[] = {36, 28, 13, 6, 13, 13, 13, 13, 13, 13};
    SDL_Texture *icons[INSTALLER_ICON_COUNT] = {0};
    for (int i = 0; i < INSTALLER_ICON_COUNT; ++i) {
        SDL_IOStream *input = SDL_IOFromConstMem(sources[i], SDL_strlen(sources[i]));
        SDL_Surface *surface = input ? IMG_LoadSizedSVG_IO(input, icon_width[i] * scale, icon_height[i] * scale) : NULL;
        if (input) {
            SDL_CloseIO(input);
        }
        if (surface) {
            icons[i] = SDL_CreateTextureFromSurface(view->renderer, surface);
            SDL_DestroySurface(surface);
        }
        if (!icons[i]) {
            for (int j = 0; j < INSTALLER_ICON_COUNT; ++j) {
                SDL_DestroyTexture(icons[j]);
            }
            SDL_DestroyTexture(canvas);
            return false;
        }
        SDL_SetTextureScaleMode(icons[i], SDL_SCALEMODE_LINEAR);
    }
    const float sizes[] = {INSTALLER_BODY_SIZE, INSTALLER_TITLE_SIZE, INSTALLER_LOGO_SIZE, INSTALLER_SMALL_SIZE};
    for (int i = 0; i < INSTALLER_FONT_COUNT; ++i) {
        if (!TTF_SetFontSize(view->fonts[i], sizes[i] * scale)) {
            for (int j = 0; j < INSTALLER_ICON_COUNT; ++j) {
                SDL_DestroyTexture(icons[j]);
            }
            SDL_DestroyTexture(canvas);
            return false;
        }
    }
    SDL_DestroyTexture(view->canvas);
    view->canvas = canvas;
    for (int i = 0; i < INSTALLER_ICON_COUNT; ++i) {
        SDL_DestroyTexture(view->icons[i]);
        view->icons[i] = icons[i];
    }
    view->canvas_scale = scale;
    view->font_scale = scale;
    Clay_ResetMeasureTextCache();
    return true;
}

void installer_renderer_destroy(InstallerRenderer *view)
{
    globe_destroy(&view->globe);
    SDL_DestroyTexture(view->background);
    SDL_DestroyTexture(view->canvas);
    for (int i = 0; i < INSTALLER_ICON_COUNT; ++i) {
        SDL_DestroyTexture(view->icons[i]);
    }
    if (view->text_engine) {
        TTF_DestroyRendererTextEngine(view->text_engine);
    }
    for (size_t i = 0; i < INSTALLER_FONT_COUNT; ++i) {
        if (view->fonts[i]) {
            TTF_CloseFont(view->fonts[i]);
        }
    }
}

static bool draw_background(InstallerRenderer *view, float offset)
{
    const int width = INSTALLER_WIDTH * view->canvas_scale;
    const int height = INSTALLER_HEIGHT * view->canvas_scale;
    if (!view->background || width != view->background_width || height != view->background_height) {
        SDL_Surface *surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
        if (!surface) {
            return false;
        }
        for (int y = 0; y < height; ++y) {
            float t = (float)y / (float)height;
            float smooth = t * t * (3.0f - 2.0f * t);
            float edge = width * (0.70f - 0.28f * smooth);
            Uint8 *row = (Uint8 *)surface->pixels + y * surface->pitch;
            for (int x = 0; x < width; ++x) {
                float distance = (edge - x) / width;
                float glow = SDL_expf(-SDL_fabsf(distance) * 90.0f);
                Uint8 *pixel = row + x * 4;
                if (distance < 0) {
                    pixel[0] = (Uint8)(255 - glow * 25);
                    pixel[1] = (Uint8)(255 - glow * 25);
                    pixel[2] = 255;
                } else {
                    float halo = SDL_expf(-distance * 48.0f) * 0.35f + glow * 0.65f;
                    pixel[0] = (Uint8)(halo * (t < 0.5f ? 105 * (1 - 2 * t) : 0));
                    pixel[1] = (Uint8)(halo * (t < 0.5f ? 100 * t : 100 + 155 * (2 * t - 1)));
                    pixel[2] = (Uint8)(halo * 255);
                }
                pixel[3] = 255;
            }
        }
        SDL_Texture *texture = SDL_CreateTextureFromSurface(view->renderer, surface);
        SDL_DestroySurface(surface);
        if (!texture) {
            return false;
        }
        SDL_DestroyTexture(view->background);
        view->background = texture;
        view->background_width = width;
        view->background_height = height;
    }
    if (!SDL_SetRenderDrawColor(view->renderer, 255, 255, 255, 255) ||
        !SDL_RenderClear(view->renderer)) {
        return false;
    }
    SDL_FRect destination = {-(float)INSTALLER_WIDTH * offset, 0, INSTALLER_WIDTH, INSTALLER_HEIGHT};
    return SDL_RenderTexture(view->renderer, view->background, NULL, &destination);
}

static bool draw_rectangle(SDL_Renderer *renderer, Clay_BoundingBox box, Clay_RectangleRenderData data)
{
    Clay_Color c = data.backgroundColor;
    Clay_CornerRadius r = data.cornerRadius;
    if (r.topLeft == 0 && r.topRight == 0 && r.bottomRight == 0 && r.bottomLeft == 0) {
        SDL_FRect rect = {box.x, box.y, box.width, box.height};
        return SDL_SetRenderDrawColor(renderer, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b, (Uint8)c.a) &&
               SDL_RenderFillRect(renderer, &rect);
    }

    enum { SEGMENTS = 10, PERIMETER = 4 * (SEGMENTS + 1) };
    float limit = SDL_min(box.width, box.height) * 0.5f;
    float radii[] = {r.topLeft, r.topRight, r.bottomRight, r.bottomLeft};
    float directions_x[] = {1, -1, -1, 1};
    float directions_y[] = {1, 1, -1, -1};
    SDL_FColor color = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f};
    SDL_Vertex vertices[1 + PERIMETER] = {
        {.position = {box.x + box.width * 0.5f, box.y + box.height * 0.5f}, .color = color},
    };
    int indices[PERIMETER * 3];
    for (int corner = 0; corner < 4; ++corner) {
        float radius = SDL_min(radii[corner], limit);
        float x = box.x + (directions_x[corner] > 0 ? radius : box.width - radius);
        float y = box.y + (directions_y[corner] > 0 ? radius : box.height - radius);
        for (int segment = 0; segment <= SEGMENTS; ++segment) {
            float angle = SDL_PI_F * 0.5f * (2 + corner + (float)segment / SEGMENTS);
            int point = corner * (SEGMENTS + 1) + segment;
            vertices[point + 1] = (SDL_Vertex){
                .position = {x + SDL_cosf(angle) * radius, y + SDL_sinf(angle) * radius},
                .color = color,
            };
            indices[point * 3] = 0;
            indices[point * 3 + 1] = point + 1;
            indices[point * 3 + 2] = (point + 1) % PERIMETER + 1;
        }
    }
    return SDL_RenderGeometry(renderer, NULL, vertices, 1 + PERIMETER, indices, PERIMETER * 3);
}

static bool draw_text(InstallerRenderer *view, Clay_BoundingBox box, Clay_TextRenderData data)
{
    if (data.stringContents.length == 0) {
        return true;
    }
    TTF_Text *text = TTF_CreateText(view->text_engine, view->fonts[data.fontId],
                                    data.stringContents.chars, (size_t)data.stringContents.length);
    if (!text) {
        return false;
    }
    Clay_Color c = data.textColor;
    float scale = view->font_scale;
    float render_scale = (float)view->canvas_scale;
    bool drawn = TTF_SetTextColor(text, (Uint8)c.r, (Uint8)c.g, (Uint8)c.b, (Uint8)c.a) &&
                 SDL_SetRenderScale(view->renderer, render_scale / scale, render_scale / scale) &&
                 TTF_DrawRendererText(text, box.x * scale, box.y * scale);
    bool restored = SDL_SetRenderScale(view->renderer, render_scale, render_scale);
    TTF_DestroyText(text);
    return drawn && restored;
}

static bool draw_icon(InstallerRenderer *view, Clay_RenderCommand *command, float opacity)
{
    int id = (int)(intptr_t)command->renderData.custom.customData - 1;
    if (id < 0 || id >= INSTALLER_ICON_COUNT) {
        return SDL_SetError("Unknown design icon");
    }
    Clay_BoundingBox box = command->boundingBox;
    SDL_FRect destination = {box.x, box.y, box.width, box.height};
    float icon_opacity = command->userData ? ((uintptr_t)command->userData - 1) / 255.0f : 1.0f;
    return SDL_SetTextureAlphaModFloat(view->icons[id], opacity * icon_opacity) &&
           SDL_RenderTexture(view->renderer, view->icons[id], NULL, &destination);
}

bool installer_renderer_draw(InstallerRenderer *view, Clay_RenderCommandArray commands,
                             float background_offset, float content_opacity, const GlobeState *globe)
{
    if (!SDL_SetRenderTarget(view->renderer, view->canvas) ||
        !SDL_SetRenderLogicalPresentation(view->renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED) ||
        !SDL_SetRenderScale(view->renderer, view->canvas_scale, view->canvas_scale) ||
        !SDL_SetRenderDrawColor(view->renderer, 0, 0, 0, 255) || !SDL_RenderClear(view->renderer)) {
        return false;
    }
    if (!SDL_SetRenderDrawBlendMode(view->renderer, SDL_BLENDMODE_BLEND) ||
        !draw_background(view, background_offset)) {
        return false;
    }
    for (int32_t i = 0; i < commands.length; ++i) {
        Clay_RenderCommand copy = *Clay_RenderCommandArray_Get(&commands, i);
        Clay_RenderCommand *command = &copy;
        switch (command->commandType) {
        case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
            command->renderData.rectangle.backgroundColor.a *= content_opacity;
            if (!draw_rectangle(view->renderer, command->boundingBox, command->renderData.rectangle)) {
                return false;
            }
            break;
        case CLAY_RENDER_COMMAND_TYPE_TEXT:
            command->renderData.text.textColor.a *= content_opacity;
            if (!draw_text(view, command->boundingBox, command->renderData.text)) {
                return false;
            }
            break;
        case CLAY_RENDER_COMMAND_TYPE_CUSTOM:
            if (command->renderData.custom.customData == (void *)11
                ? !globe_draw(&view->globe, view->renderer, command->boundingBox, globe, content_opacity)
                : !draw_icon(view, command, content_opacity)) {
                return false;
            }
            break;
        default:
            return SDL_SetError("Unsupported Clay render command: %d", (int)command->commandType);
        }
    }
    if (!SDL_SetRenderTarget(view->renderer, NULL) ||
        !SDL_SetRenderDrawColor(view->renderer, 255, 255, 255, 255) ||
        !SDL_RenderClear(view->renderer) ||
        !SDL_RenderTexture(view->renderer, view->canvas, NULL, NULL)) {
        return false;
    }
    return SDL_RenderPresent(view->renderer);
}
