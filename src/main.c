#include "renderer.h"
#include "localization/en/strings.h"
#include "geography.h"

#include <SDL3/SDL_main.h>
#include <stdlib.h>

typedef struct {
    InstallerPage page;
    InstallerAction focused;
    InstallerAction pressed;
    float mouse_x;
    float mouse_y;
    bool transitioning;
    Uint64 transition_start;
    InstallBackend backend;
    InstallerPage transition_from;
    float primary_hover;
    float secondary_hover;
    InstallerSelections selections;
    bool keys_down[SDL_SCANCODE_COUNT];
    float key_highlights[SDL_SCANCODE_COUNT];
    GlobeState globe;
    Geography geography;
} Installer;

static void report_clay_error(Clay_ErrorData error)
{
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Clay: %.*s", (int)error.errorText.length, error.errorText.chars);
}

static void select_option(InstallerSelections *selections, InstallerAction field, int option)
{
    selections->selected[field - INSTALLER_REGION] = option;
    if (field == INSTALLER_REGION) {
        for (int i = 1; i < 4; ++i) {
            selections->selected[i] = option;
        }
        selections->regions.selected = -1;
        selections->regions.query[0] = '\0';
        regions_filter(&selections->regions, option);
    }
}

static bool activate(Installer *installer, InstallerAction action)
{
    if (action == INSTALLER_NO_ACTION) {
        installer->selections.open = INSTALLER_NO_ACTION;
        return true;
    }
    if (action == INSTALLER_DISK_ONE || action == INSTALLER_DISK_TWO) {
        if ((int)(action - INSTALLER_DISK_ONE) >= installer->selections.disk_count) return true;
        installer->selections.disk = action - INSTALLER_DISK_ONE;
        installer->focused = action;
        return true;
    }
    if (action == INSTALLER_METHOD_ERASE || action == INSTALLER_METHOD_MANUAL) {
        if (action == INSTALLER_METHOD_MANUAL) return true;
        installer->selections.disk_method = action - INSTALLER_METHOD_ERASE;
        installer->focused = action;
        return true;
    }
    if (action >= INSTALLER_ACCOUNT_USERNAME && action <= INSTALLER_ACCOUNT_PASSWORD) {
        AccountField *field = &installer->selections.account.fields[action - INSTALLER_ACCOUNT_USERNAME];
        field->cursor = field->anchor = SDL_strlen(field->text);
        installer->focused = action;
        return true;
    }
    if ((action >= INSTALLER_REGION && action <= INSTALLER_KEYBOARD_LAYOUT) || action == INSTALLER_SUBREGION) {
        installer->selections.open = installer->selections.open == action ? INSTALLER_NO_ACTION : action;
        if (installer->selections.open == INSTALLER_SUBREGION) {
            installer->selections.regions.query[0] = '\0';
            regions_filter(&installer->selections.regions, installer->selections.selected[0]);
        }
        installer->focused = action;
        return true;
    }
    if (action >= INSTALLER_OPTION_FIRST && action <= INSTALLER_OPTION_LAST) {
        InstallerAction field = installer->selections.open;
        if (field == INSTALLER_SUBREGION) {
            RegionList *regions = &installer->selections.regions;
            int position = regions->offset + action - INSTALLER_OPTION_FIRST;
            if (position < regions->match_count) {
                regions->selected = regions->matches[position];
                installer->selections.open = INSTALLER_NO_ACTION;
                installer->focused = field;
            }
            return true;
        }
        if (field >= INSTALLER_REGION && field <= INSTALLER_KEYBOARD_LAYOUT) {
            select_option(&installer->selections, field, action - INSTALLER_OPTION_FIRST);
            installer->selections.open = INSTALLER_NO_ACTION;
            installer->focused = field;
        }
        return true;
    }
    installer->selections.open = INSTALLER_NO_ACTION;
    if (action == INSTALLER_PRIMARY && installer->page == INSTALLER_DISK &&
        (installer->selections.disk < 0 || installer->selections.disk_method < 0)) {
        return true;
    }
    if (action == INSTALLER_PRIMARY && installer->page == INSTALLER_ACCOUNT &&
        account_validate(&installer->selections.account) != ACCOUNT_VALID) {
        return true;
    }
    if (installer->page == INSTALLER_PROGRESS) {
        return action != INSTALLER_PRIMARY || installer->selections.install_state == 0;
    }
    if (action == INSTALLER_SECONDARY && installer->page == INSTALLER_WELCOME) {
        return false;
    }
    installer->transition_from = installer->page;
    SDL_zeroa(installer->keys_down);
    installer->page = action == INSTALLER_PRIMARY ? installer->page + 1 : installer->page - 1;
    installer->transition_start = SDL_GetTicks();
    if (installer->page == INSTALLER_PROGRESS) {
        InstallerSelections *s = &installer->selections;
        if (!backend_start(&installer->backend, s->disks[s->disk].path,
                           s->account.fields[ACCOUNT_USERNAME].text, s->account.fields[ACCOUNT_PASSWORD].text)) {
            s->install_state = -1;
            SDL_strlcpy(s->install_message, "Could not start installation process.", sizeof(s->install_message));
        }
        SDL_zero(s->account.fields[ACCOUNT_PASSWORD]);
        installer->selections.install_progress = 0;
        SDL_strlcpy(installer->selections.install_percent, "0%", sizeof(installer->selections.install_percent));
    }
    installer->transitioning = true;
    installer->pressed = INSTALLER_NO_ACTION;
    installer->focused = installer->page == INSTALLER_ACCOUNT ? INSTALLER_ACCOUNT_USERNAME : INSTALLER_PRIMARY;
    return true;
}

static bool handle_event(Installer *installer, const SDL_Event *event)
{
    if ((event->type == SDL_EVENT_KEY_DOWN || event->type == SDL_EVENT_KEY_UP) &&
        event->key.scancode > SDL_SCANCODE_UNKNOWN && event->key.scancode < SDL_SCANCODE_COUNT) {
        installer->keys_down[event->key.scancode] =
            event->type == SDL_EVENT_KEY_DOWN && installer->page == INSTALLER_KEYBOARD && !installer->transitioning;
    }
    if (installer->transitioning && event->type != SDL_EVENT_QUIT &&
        event->type != SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
        event->type != SDL_EVENT_MOUSE_MOTION && event->type != SDL_EVENT_WINDOW_MOUSE_LEAVE &&
        event->type != SDL_EVENT_WINDOW_FOCUS_LOST) {
        return true;
    }
    switch (event->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        return installer->page == INSTALLER_PROGRESS && installer->selections.install_state == 0;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        installer->mouse_x = -1;
        installer->mouse_y = -1;
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        installer->pressed = INSTALLER_NO_ACTION;
        SDL_zeroa(installer->keys_down);
        installer->globe.dragging = false;
        SDL_CaptureMouse(false);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        installer->mouse_x = event->motion.x;
        installer->mouse_y = event->motion.y;
        if (installer->globe.dragging) {
            GlobeState *globe = &installer->globe;
            float dx = event->motion.x - globe->last_x;
            float dy = event->motion.y - globe->last_y;
            globe->longitude -= dx * 0.008f;
            globe->latitude = SDL_clamp(globe->latitude + dy * 0.008f, -1.35f, 1.35f);
            globe->last_x = event->motion.x;
            globe->last_y = event->motion.y;
            float distance_x = event->motion.x - globe->start_x;
            float distance_y = event->motion.y - globe->start_y;
            if (distance_x * distance_x + distance_y * distance_y > 16) globe->moved = true;
        }
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (installer->selections.open == INSTALLER_SUBREGION && event->text.text) {
            RegionList *regions = &installer->selections.regions;
            if (SDL_strlen(regions->query) + SDL_strlen(event->text.text) < sizeof(regions->query)) {
                SDL_strlcat(regions->query, event->text.text, sizeof(regions->query));
                regions_filter(regions, installer->selections.selected[0]);
            }
        } else if (installer->page == INSTALLER_ACCOUNT &&
                   installer->focused >= INSTALLER_ACCOUNT_USERNAME &&
                   installer->focused <= INSTALLER_ACCOUNT_PASSWORD && event->text.text) {
            AccountField *field = &installer->selections.account.fields[installer->focused - INSTALLER_ACCOUNT_USERNAME];
            account_insert(field, event->text.text);
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (installer->selections.open == INSTALLER_SUBREGION) {
            RegionList *regions = &installer->selections.regions;
            int direction = event->wheel.y > 0 ? -1 : event->wheel.y < 0 ? 1 : 0;
            if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) direction = -direction;
            int max_offset = SDL_max(0, regions->match_count - REGION_VISIBLE);
            regions->offset = SDL_clamp(regions->offset + direction * 3, 0, max_offset);
            if (regions->match_count > 0) {
                regions->cursor = SDL_clamp(regions->cursor, regions->offset,
                                             SDL_min(regions->match_count - 1, regions->offset + REGION_VISIBLE - 1));
            }
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        if (event->button.button != SDL_BUTTON_LEFT) {
            break;
        }
        installer->mouse_x = event->button.x;
        installer->mouse_y = event->button.y;
        Clay_ElementData earth = Clay_GetElementData(CLAY_ID("Globe"));
        if (event->type == SDL_EVENT_MOUSE_BUTTON_UP && installer->globe.dragging) {
            if (!installer->globe.moved && earth.found &&
                globe_contains(earth.boundingBox, event->button.x, event->button.y)) {
                globe_select(&installer->globe, earth.boundingBox, event->button.x, event->button.y);
                GlobeState *globe = &installer->globe;
                double lat = globe->selected_latitude * 180.0 / SDL_PI_D;
                double lon = globe->selected_longitude * 180.0 / SDL_PI_D;
                GeographyMatch match = geography_find(&installer->geography, &installer->selections.regions,
                                                       lat, lon);
                if (match.country >= 0) {
                    if (installer->selections.selected[0] != match.country) {
                        select_option(&installer->selections, INSTALLER_REGION, match.country);
                    }
                    installer->selections.regions.selected = match.region;
                    if (match.region < 0) {
                        SDL_snprintf(globe->location, sizeof(globe->location), L_GLOBE_PICK_REGION, lat, lon);
                    }
                } else {
                    installer->selections.regions.selected = -1;
                    SDL_snprintf(globe->location, sizeof(globe->location), L_GLOBE_OUTSIDE, lat, lon);
                }
            }
            installer->globe.dragging = false;
            SDL_CaptureMouse(false);
            break;
        }
        if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && installer->page == INSTALLER_SETUP &&
            earth.found && globe_contains(earth.boundingBox, event->button.x, event->button.y)) {
            installer->selections.open = INSTALLER_NO_ACTION;
            installer->pressed = INSTALLER_NO_ACTION;
            installer->globe.dragging = true;
            installer->globe.moved = false;
            installer->globe.start_x = installer->globe.last_x = event->button.x;
            installer->globe.start_y = installer->globe.last_y = event->button.y;
            SDL_CaptureMouse(true);
            break;
        }
        InstallerAction hit = installer_action_at(installer->mouse_x, installer->mouse_y,
                                                   installer->page, &installer->selections);
        if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            installer->pressed = hit;
            if (hit != INSTALLER_NO_ACTION) {
                installer->focused = hit;
            }
        } else {
            InstallerAction pressed = installer->pressed;
            installer->pressed = INSTALLER_NO_ACTION;
            if (hit == pressed) {
                return activate(installer, hit);
            }
        }
        break;
    }
    case SDL_EVENT_KEY_DOWN:
        if (event->key.repeat && event->key.key != SDLK_BACKSPACE && event->key.key != SDLK_DELETE &&
            event->key.key != SDLK_LEFT && event->key.key != SDLK_RIGHT) {
            break;
        }
        if (installer->page == INSTALLER_ACCOUNT && installer->focused >= INSTALLER_ACCOUNT_USERNAME &&
            installer->focused <= INSTALLER_ACCOUNT_PASSWORD) {
            SDL_Keycode key = event->key.key;
            if (key == SDLK_SPACE) break;
            if (key != SDLK_TAB && key != SDLK_RETURN && key != SDLK_KP_ENTER && key != SDLK_ESCAPE) {
                int index = installer->focused - INSTALLER_ACCOUNT_USERNAME;
                account_key(&installer->selections.account.fields[index], key, event->key.mod,
                            index == ACCOUNT_PASSWORD);
                break;
            }
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                installer->focused = installer->focused == INSTALLER_ACCOUNT_PASSWORD
                                         ? INSTALLER_PRIMARY : installer->focused + 1;
                break;
            }
        }
        switch (event->key.key) {
        case SDLK_TAB:
            installer->selections.open = INSTALLER_NO_ACTION;
            if (installer->page == INSTALLER_SETUP) {
                const InstallerAction order[] = {INSTALLER_REGION, INSTALLER_SUBREGION, INSTALLER_LANGUAGE, INSTALLER_TIME_ZONE,
                                                  INSTALLER_SECONDARY, INSTALLER_PRIMARY};
                int index = 0;
                while (index < 6 && order[index] != installer->focused) {
                    ++index;
                }
                int direction = (event->key.mod & SDL_KMOD_SHIFT) ? -1 : 1;
                installer->focused = order[(index + direction + 6) % 6];
            } else if (installer->page == INSTALLER_KEYBOARD) {
                const InstallerAction order[] = {INSTALLER_KEYBOARD_LAYOUT, INSTALLER_SECONDARY, INSTALLER_PRIMARY};
                int index = 0;
                while (index < 3 && order[index] != installer->focused) {
                    ++index;
                }
                int direction = (event->key.mod & SDL_KMOD_SHIFT) ? -1 : 1;
                installer->focused = order[(index + direction + 3) % 3];
            } else if (installer->page == INSTALLER_DISK) {
                const InstallerAction order[] = {INSTALLER_DISK_ONE, INSTALLER_DISK_TWO, INSTALLER_METHOD_ERASE,
                                                  INSTALLER_METHOD_MANUAL, INSTALLER_SECONDARY, INSTALLER_PRIMARY};
                int index = 0;
                while (index < 6 && order[index] != installer->focused) {
                    ++index;
                }
                int direction = (event->key.mod & SDL_KMOD_SHIFT) ? -1 : 1;
                installer->focused = order[(index + direction + 6) % 6];
            } else if (installer->page == INSTALLER_ACCOUNT) {
                const InstallerAction order[] = {INSTALLER_ACCOUNT_USERNAME, INSTALLER_ACCOUNT_PASSWORD,
                                                  INSTALLER_SECONDARY, INSTALLER_PRIMARY};
                int index = 0;
                while (index < 4 && order[index] != installer->focused) ++index;
                int direction = (event->key.mod & SDL_KMOD_SHIFT) ? -1 : 1;
                installer->focused = order[(index + direction + 4) % 4];
            } else if (installer->page == INSTALLER_NETWORK || installer->page == INSTALLER_DISK_REVIEW) {
                installer->focused = installer->focused == INSTALLER_PRIMARY ? INSTALLER_SECONDARY : INSTALLER_PRIMARY;
            }
            break;
        case SDLK_DOWN:
        case SDLK_UP:
            if (installer->selections.open == INSTALLER_SUBREGION) {
                RegionList *regions = &installer->selections.regions;
                if (regions->match_count > 0) {
                    int direction = event->key.key == SDLK_DOWN ? 1 : -1;
                    regions->cursor = SDL_clamp(regions->cursor + direction, 0, regions->match_count - 1);
                    if (regions->cursor < regions->offset) regions->offset = regions->cursor;
                    if (regions->cursor >= regions->offset + REGION_VISIBLE)
                        regions->offset = regions->cursor - REGION_VISIBLE + 1;
                }
                break;
            }
            if (installer->selections.open != INSTALLER_NO_ACTION) {
                int index = installer->selections.open - INSTALLER_REGION;
                int direction = event->key.key == SDLK_DOWN ? 1 : -1;
                int option = (installer->selections.selected[index] + direction + INSTALLER_COUNTRY_COUNT)
                             % INSTALLER_COUNTRY_COUNT;
                select_option(&installer->selections, installer->selections.open, option);
            }
            break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE:
            if (installer->selections.open == INSTALLER_SUBREGION) {
                if (event->key.key != SDLK_SPACE && installer->selections.regions.match_count > 0) {
                    RegionList *regions = &installer->selections.regions;
                    regions->selected = regions->matches[regions->cursor];
                    installer->selections.open = INSTALLER_NO_ACTION;
                }
                break;
            }
            if (installer->selections.open != INSTALLER_NO_ACTION) {
                installer->selections.open = INSTALLER_NO_ACTION;
                break;
            }
            return activate(installer, installer->focused);
        case SDLK_BACKSPACE:
            if (installer->selections.open == INSTALLER_SUBREGION) {
                RegionList *regions = &installer->selections.regions;
                size_t length = SDL_strlen(regions->query);
                if (length) {
                    do { --length; } while (length && ((unsigned char)regions->query[length] & 0xC0) == 0x80);
                    regions->query[length] = '\0';
                    regions_filter(regions, installer->selections.selected[0]);
                }
            }
            break;
        case SDLK_ESCAPE:
            if (installer->selections.open != INSTALLER_NO_ACTION) {
                installer->selections.open = INSTALLER_NO_ACTION;
                break;
            }
            return activate(installer, INSTALLER_SECONDARY);
        }
        break;
    }
    return true;
}

static void installer_cleanup(Installer *installer)
{
    SDL_zero(installer->selections.account);
    geography_destroy(&installer->geography);
    regions_destroy(&installer->selections.regions);
}

static bool run_installer(InstallerRenderer *renderer)
{
    Installer installer = {.focused = INSTALLER_PRIMARY, .mouse_x = -1, .mouse_y = -1};
    installer.selections.disk_count = backend_disks(installer.selections.disks);
    installer.selections.disk = -1;
    installer.selections.disk_method = -1;
    SDL_strlcpy(installer.selections.install_percent, "0%", sizeof(installer.selections.install_percent));
    installer.globe.longitude = 0.35f;
    installer.globe.latitude = 0.3f;
    if (!regions_load(&installer.selections.regions)) {
        regions_destroy(&installer.selections.regions);
        return false;
    }
    geography_init(&installer.geography);
    Uint64 last_frame = SDL_GetTicks();
    do {
        Uint64 now = SDL_GetTicks();
        if (installer.page == INSTALLER_PROGRESS && installer.selections.install_state == 0 && installer.backend.pid) {
            int percent = (int)(installer.selections.install_progress * 100);
            int state = backend_poll(&installer.backend, &percent, installer.selections.install_message,
                                     sizeof(installer.selections.install_message));
            installer.selections.install_state = state;
            installer.selections.install_progress = state == 1 ? 1.0f : SDL_min(percent, 99) / 100.0f;
            SDL_snprintf(installer.selections.install_percent, sizeof(installer.selections.install_percent),
                         "%d%%", state == 1 ? 100 : percent);
        }

        float delta = SDL_min((now - last_frame) / 1000.0f, 0.1f);
        last_frame = now;
        float progress = installer.transitioning ? SDL_min((now - installer.transition_start) / 650.0f, 1.0f) : 1.0f;
        if (installer.transitioning && progress >= 1.0f) {
            installer.transitioning = false;
        }
        float eased = progress * progress * (3.0f - 2.0f * progress);
        float background_offset = installer.page == INSTALLER_WELCOME ? 1.0f - eased : 1.0f;
        if (installer.transitioning && installer.transition_from == INSTALLER_WELCOME) {
            background_offset = eased;
        }
        InstallerPage visible_page = installer.transitioning && progress < 0.5f ? installer.transition_from : installer.page;
        float opacity = installer.transitioning ? SDL_fabsf(2.0f * progress - 1.0f) : 1.0f;
        if (!installer_renderer_update_scale(renderer)) {
            installer_cleanup(&installer);
            return false;
        }
        Clay_SetLayoutDimensions((Clay_Dimensions){INSTALLER_WIDTH, INSTALLER_HEIGHT});
        InstallerAction hovered = installer_action_at(installer.mouse_x, installer.mouse_y,
                                                        visible_page, &installer.selections);
        float blend = 1.0f - SDL_expf(-delta * 14.0f);
        if (!installer.globe.dragging) {
            installer.globe.longitude = SDL_fmodf(installer.globe.longitude + delta * 0.06f, 2 * SDL_PI_F);
        }
        if (installer.selections.open != INSTALLER_NO_ACTION &&
            installer.selections.open != installer.selections.visible_menu) {
            installer.selections.visible_menu = installer.selections.open;
            installer.selections.menu_progress = 0.0f;
        }
        float menu_step = delta / 0.18f;
        if (installer.selections.open != INSTALLER_NO_ACTION) {
            installer.selections.menu_progress = SDL_min(1.0f, installer.selections.menu_progress + menu_step);
        } else {
            installer.selections.menu_progress = SDL_max(0.0f, installer.selections.menu_progress - menu_step);
            if (installer.selections.menu_progress == 0.0f) {
                installer.selections.visible_menu = INSTALLER_NO_ACTION;
            }
        }
        installer.primary_hover += ((hovered == INSTALLER_PRIMARY) - installer.primary_hover) * blend;
        installer.secondary_hover += ((hovered == INSTALLER_SECONDARY) - installer.secondary_hover) * blend;
        for (int i = 0; i < 4; ++i) {
            bool selected = i < 2 ? installer.selections.disk == i : installer.selections.disk_method == i - 2;
            installer.selections.storage_highlights[i] +=
                (selected - installer.selections.storage_highlights[i]) * blend;
        }
        for (int i = 0; i < SDL_SCANCODE_COUNT; ++i) {
            installer.key_highlights[i] += (installer.keys_down[i] - installer.key_highlights[i]) * blend;
        }
        for (int i = 0; i < ACCOUNT_FIELD_COUNT; ++i) {
            account_prepare(&installer.selections.account.fields[i],
                            i == ACCOUNT_PASSWORD);
        }
        Clay_RenderCommandArray commands = installer_layout(visible_page, installer.focused,
                                                            installer.primary_hover, installer.secondary_hover,
                                                            installer.pressed, &installer.selections,
                                                            installer.key_highlights, &installer.globe);
        if (!installer_renderer_draw(renderer, commands, background_offset, opacity, &installer.globe)) {
            installer_cleanup(&installer);
            return false;
        }

        SDL_Event event;
        if (SDL_WaitEventTimeout(&event, 8)) {
            do {
                if (!SDL_ConvertEventToRenderCoordinates(renderer->renderer, &event)) {
                    installer_cleanup(&installer);
                    return false;
                }
                if (!handle_event(&installer, &event)) {
                    installer_cleanup(&installer);
                    return true;
                }
            } while (SDL_PollEvent(&event));
        }
    } while (true);
}

int main(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL: %s", SDL_GetError());
        return EXIT_FAILURE;
    }
    if (!TTF_Init()) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_ttf: %s", SDL_GetError());
        SDL_Quit();
        return EXIT_FAILURE;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    InstallerRenderer view = {0};
    int status = EXIT_FAILURE;
    size_t arena_size = Clay_MinMemorySize();
    void *arena_memory = malloc(arena_size);

    if (!arena_memory) {
        SDL_SetError("Could not allocate the Clay arena");
        goto cleanup;
    }
    if (!SDL_CreateWindowAndRenderer(L_WINDOW_TITLE, INSTALLER_WIDTH, INSTALLER_HEIGHT,
                                     SDL_WINDOW_RESIZABLE, &window, &renderer) ||
        !SDL_SetWindowMinimumSize(window, 420, 340) ||
        !SDL_SetRenderLogicalPresentation(renderer, INSTALLER_WIDTH, INSTALLER_HEIGHT,
                                          SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
        goto cleanup;
    }
    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(arena_size, arena_memory);
    if (!Clay_Initialize(arena, (Clay_Dimensions){0}, (Clay_ErrorHandler){.errorHandlerFunction = report_clay_error})) {
        SDL_SetError("Could not initialize Clay");
        goto cleanup;
    }
    if (SDL_StartTextInput(window) && installer_renderer_init(&view, renderer) && run_installer(&view)) {
        status = EXIT_SUCCESS;
    }

cleanup:
    if (status != EXIT_SUCCESS) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "HL Installer: %s", SDL_GetError());
    }
    installer_renderer_destroy(&view);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    free(arena_memory);
    TTF_Quit();
    SDL_Quit();
    return status;
}
