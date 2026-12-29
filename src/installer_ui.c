#include "installer_ui.h"
#include "localization/en/strings.h"

#include <SDL3/SDL_stdinc.h>
#include <stdint.h>

static Clay_ElementId action_id(InstallerAction action)
{
    return CLAY_IDI("Action", action);
}

static void action_button(InstallerAction action, Clay_String label, InstallerAction focused,
                          float hover, InstallerAction pressed, bool enabled)
{
    float target = action == pressed ? -27 : 25;
    Clay_Color fill = {0, 126 + target * hover, 124 + target * hover, 255};
    if (!enabled) fill = (Clay_Color){165, 181, 181, 255};
    CLAY(action_id(action), {
        .layout = {.padding = CLAY_PADDING_ALL(2)},
        .backgroundColor = action == focused ? (Clay_Color){255, 255, 255, 255} : (Clay_Color){0},
        .cornerRadius = CLAY_CORNER_RADIUS(6),
    }) {
        CLAY_AUTO_ID({
            .layout = {
                .sizing = {CLAY_SIZING_FIT(124, 0), CLAY_SIZING_FIXED(30)},
                .padding = {.left = 16, .right = 16},
                .childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER},
            },
            .backgroundColor = fill,
            .cornerRadius = CLAY_CORNER_RADIUS(5),
        }) {
            CLAY_TEXT(label, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                              .textColor = {255, 255, 255, 255}});
        }
    }
}

static void setting_control(InstallerAction field, const InstallerSelections *selections,
                            InstallerAction focused)
{
    int selected = selections->selected[field - INSTALLER_REGION];
    const char *const *options = installer_option_labels[field - INSTALLER_REGION];
    Clay_String selected_label = {.isStaticallyAllocated = true, .chars = options[selected],
                                  .length = (int32_t)SDL_strlen(options[selected])};
    CLAY(action_id(field), {
        .layout = {.sizing = {CLAY_SIZING_FIXED(200), CLAY_SIZING_FIXED(28)},
                   .padding = {.left = 8, .right = 8}, .childGap = 5,
                   .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
        .backgroundColor = field == focused ? (Clay_Color){184, 218, 216, 255} : (Clay_Color){214, 214, 214, 255},
        .cornerRadius = CLAY_CORNER_RADIUS(5),
    }) {
        CLAY_TEXT(selected_label, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                     .textColor = {0, 0, 0, 255}, .wrapMode = CLAY_TEXT_WRAP_NONE});
        if (field == INSTALLER_REGION) {
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIXED(19), CLAY_SIZING_FIXED(13)}},
                          .custom = {.customData = (void *)(intptr_t)(selected == 0 ? 3 : selected + 4)}}) {}
        }
        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}}}) {}
        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIXED(9), CLAY_SIZING_FIXED(6)}},
                      .custom = {.customData = (void *)4}}) {}
        if (selections->visible_menu == field) {
            float progress = selections->menu_progress;
            float eased = progress * progress * (3.0f - 2.0f * progress);
            CLAY(CLAY_ID("OptionMenu"), {
                .layout = {.sizing = {CLAY_SIZING_FIXED(200), CLAY_SIZING_FIT(0)},
                           .padding = CLAY_PADDING_ALL(3), .childGap = 2,
                           .layoutDirection = CLAY_TOP_TO_BOTTOM},
                .backgroundColor = {238, 238, 238, 255 * eased}, .cornerRadius = CLAY_CORNER_RADIUS(5),
                .floating = {.attachTo = CLAY_ATTACH_TO_PARENT, .zIndex = 10,
                             .attachPoints = field == INSTALLER_KEYBOARD_LAYOUT
                                 ? (Clay_FloatingAttachPoints){CLAY_ATTACH_POINT_LEFT_BOTTOM, CLAY_ATTACH_POINT_LEFT_TOP}
                                 : (Clay_FloatingAttachPoints){CLAY_ATTACH_POINT_LEFT_TOP, CLAY_ATTACH_POINT_LEFT_BOTTOM},
                             .offset = {0, field == INSTALLER_KEYBOARD_LAYOUT ? -3 + 9 * (1 - eased)
                                                                              : 3 - 9 * (1 - eased)}},
            }) {
                for (int i = 0; i < INSTALLER_COUNTRY_COUNT; ++i) {
                    Clay_String label = {.isStaticallyAllocated = true, .chars = options[i],
                                         .length = (int32_t)SDL_strlen(options[i])};
                    CLAY(action_id(INSTALLER_OPTION_FIRST + i), {
                        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(30)},
                                   .padding = {.left = 8, .right = 8},
                                   .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
                        .backgroundColor = i == selected ? (Clay_Color){214, 214, 214, 255 * eased}
                                                         : (Clay_Color){238, 238, 238, 255 * eased},
                        .cornerRadius = CLAY_CORNER_RADIUS(4),
                    }) {
                        if (field == INSTALLER_REGION) {
                            CLAY_AUTO_ID({
                                .layout = {.sizing = {CLAY_SIZING_FIXED(19), CLAY_SIZING_FIXED(13)},
                                           .padding = {.right = 0}},
                                .custom = {.customData = (void *)(intptr_t)(i == 0 ? 3 : i + 4)},
                                .userData = (void *)(uintptr_t)(1 + (int)(eased * 255)),
                            }) {}
                            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIXED(6), CLAY_SIZING_FIXED(1)}}}) {}
                        }
                        CLAY_TEXT(label, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                               .textColor = {0, 0, 0, 255 * eased}, .wrapMode = CLAY_TEXT_WRAP_NONE});
                    }
                }
            }
        }
    }
}

static void setting_field(Clay_String label, InstallerAction field,
                          const InstallerSelections *selections, InstallerAction focused)
{
    CLAY_AUTO_ID({.layout = {.layoutDirection = CLAY_TOP_TO_BOTTOM, .childGap = 7}}) {
        CLAY_TEXT(label, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                          .textColor = {0, 0, 0, 255}});
        setting_control(field, selections, focused);
    }
}

static void region_control(const InstallerSelections *selections, InstallerAction focused)
{
    const RegionList *regions = &selections->regions;
    const char *name = regions->selected >= 0 ? regions->entries[regions->selected].name : L_CHOOSE_REGION;
    Clay_String value = {.chars = name, .length = (int32_t)SDL_strlen(name)};
    CLAY_AUTO_ID({.layout = {.layoutDirection = CLAY_TOP_TO_BOTTOM, .childGap = 7}}) {
        CLAY_TEXT(CLAY_STRING(L_SUBREGION), {.fontId = INSTALLER_BODY_FONT,
                  .fontSize = INSTALLER_BODY_SIZE, .textColor = {0, 0, 0, 255}});
        CLAY(action_id(INSTALLER_SUBREGION), {
            .layout = {.sizing = {CLAY_SIZING_FIXED(270), CLAY_SIZING_FIXED(28)},
                       .padding = {.left = 8, .right = 8}, .childGap = 5,
                       .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
            .backgroundColor = focused == INSTALLER_SUBREGION ? (Clay_Color){184, 218, 216, 255}
                                                              : (Clay_Color){214, 214, 214, 255},
            .cornerRadius = CLAY_CORNER_RADIUS(5),
        }) {
            CLAY_TEXT(value, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                              .textColor = {0, 0, 0, 255}, .wrapMode = CLAY_TEXT_WRAP_NONE});
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}}}) {}
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIXED(9), CLAY_SIZING_FIXED(6)}},
                          .custom = {.customData = (void *)4}}) {}
            if (selections->visible_menu == INSTALLER_SUBREGION) {
                float p = selections->menu_progress;
                float eased = p * p * (3 - 2 * p);
                CLAY(CLAY_ID("RegionMenu"), {
                    .layout = {.sizing = {CLAY_SIZING_FIXED(300), CLAY_SIZING_FIT(0)},
                               .padding = CLAY_PADDING_ALL(4), .childGap = 2,
                               .layoutDirection = CLAY_TOP_TO_BOTTOM},
                    .backgroundColor = {238, 238, 238, 255 * eased}, .cornerRadius = CLAY_CORNER_RADIUS(5),
                    .floating = {.attachTo = CLAY_ATTACH_TO_PARENT, .zIndex = 10,
                                 .attachPoints = {CLAY_ATTACH_POINT_LEFT_TOP, CLAY_ATTACH_POINT_LEFT_BOTTOM},
                                 .offset = {0, 3 - 9 * (1 - eased)}},
                }) {
                    const char *query = regions->query[0] ? regions->query : L_REGION_SEARCH;
                    Clay_String search = {.chars = query, .length = (int32_t)SDL_strlen(query)};
                    CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(30)},
                                            .padding = {.left = 8}, .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
                                  .backgroundColor = {255, 255, 255, 255 * eased},
                                  .cornerRadius = CLAY_CORNER_RADIUS(4)}) {
                        CLAY_TEXT(search, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                  .textColor = {80, 80, 80, 255 * eased}, .wrapMode = CLAY_TEXT_WRAP_NONE});
                        if (regions->query[0] && selections->open == INSTALLER_SUBREGION) {
                            CLAY_TEXT(CLAY_STRING("|"), {.fontId = INSTALLER_SMALL_FONT,
                                      .fontSize = INSTALLER_SMALL_SIZE, .textColor = {0, 128, 128, 255 * eased}});
                        }
                    }
                    for (int i = 0; i < REGION_VISIBLE && regions->offset + i < regions->match_count; ++i) {
                        int index = regions->matches[regions->offset + i];
                        const char *label = regions->entries[index].name;
                        Clay_String text = {.chars = label, .length = (int32_t)SDL_strlen(label)};
                        CLAY(action_id(INSTALLER_OPTION_FIRST + i), {
                            .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(28)},
                                       .padding = {.left = 8}, .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
                            .backgroundColor = regions->offset + i == regions->cursor
                                               ? (Clay_Color){214, 214, 214, 255 * eased}
                                               : (Clay_Color){238, 238, 238, 255 * eased},
                            .cornerRadius = CLAY_CORNER_RADIUS(4),
                        }) {
                            CLAY_TEXT(text, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                      .textColor = {0, 0, 0, 255 * eased}, .wrapMode = CLAY_TEXT_WRAP_NONE});
                        }
                    }
                    if (regions->match_count == 0) {
                        CLAY_TEXT(CLAY_STRING(L_NO_REGIONS), {.fontId = INSTALLER_SMALL_FONT,
                                  .fontSize = INSTALLER_SMALL_SIZE, .textColor = {100, 100, 100, 255 * eased}});
                    }
                    if (regions->match_count > REGION_VISIBLE) {
                        CLAY_TEXT(CLAY_STRING(L_REGION_SCROLL), {.fontId = INSTALLER_SMALL_FONT,
                                  .fontSize = INSTALLER_SMALL_SIZE, .textColor = {100, 100, 100, 255 * eased}});
                    }
                }
            }
        }
    }
}

static void keyboard_row(const char *keys, const SDL_Scancode *scancodes, size_t count,
                         const float *highlights)
{
    CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIT(0), CLAY_SIZING_FIT(0)}, .childGap = 5}}) {
        size_t remaining = SDL_strlen(keys);
        const char *next = keys;
        for (size_t i = 0; i < count && remaining; ++i) {
            const char *start = next;
            SDL_StepUTF8(&next, &remaining);
            Clay_String letter = {.chars = start, .length = (int32_t)(next - start)};
            SDL_Scancode scancode = scancodes[i];
            float highlight = highlights[scancode];
            CLAY(CLAY_IDI("KeyboardKey", scancode), {
                .layout = {.sizing = {CLAY_SIZING_FIXED(45), CLAY_SIZING_FIXED(45)},
                           .childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER}},
                .backgroundColor = {54 - 54 * highlight, 54 + 74 * highlight, 54 + 74 * highlight, 255},
                .cornerRadius = CLAY_CORNER_RADIUS(5),
            }) {
                CLAY_TEXT(letter, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                   .textColor = {255, 255, 255, 255}});
            }
        }
    }
}

static void keyboard_preview(const InstallerSelections *selections, InstallerAction focused,
                             const float *highlights)
{
    static const SDL_Scancode first_row[] = {
        SDL_SCANCODE_GRAVE, SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R,
        SDL_SCANCODE_T, SDL_SCANCODE_Y, SDL_SCANCODE_U, SDL_SCANCODE_I, SDL_SCANCODE_O,
        SDL_SCANCODE_P, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_RIGHTBRACKET,
    };
    static const SDL_Scancode second_row[] = {
        SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_F, SDL_SCANCODE_G,
        SDL_SCANCODE_H, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L,
        SDL_SCANCODE_SEMICOLON, SDL_SCANCODE_APOSTROPHE,
    };
    static const SDL_Scancode third_row[] = {
        SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_V, SDL_SCANCODE_B,
        SDL_SCANCODE_N, SDL_SCANCODE_M, SDL_SCANCODE_COMMA, SDL_SCANCODE_PERIOD,
    };
    CLAY(CLAY_ID("KeyboardArea"), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
                   .childGap = 18, .layoutDirection = CLAY_TOP_TO_BOTTOM,
                   .childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER}},
    }) {
        CLAY(CLAY_ID("KeyboardPreview"), {
            .layout = {.sizing = {CLAY_SIZING_GROW(0, 700), CLAY_SIZING_FIT(0)},
                       .padding = CLAY_PADDING_ALL(12), .childGap = 5,
                       .layoutDirection = CLAY_TOP_TO_BOTTOM, .childAlignment = {.x = CLAY_ALIGN_X_CENTER}},
            .backgroundColor = {30, 30, 30, 255}, .cornerRadius = CLAY_CORNER_RADIUS(10),
        }) {
            int layout = selections->selected[INSTALLER_KEYBOARD_LAYOUT - INSTALLER_REGION];
            const char *first = L_KEYBOARD_ROW_ONE;
            const char *second = L_KEYBOARD_ROW_TWO;
            const char *third = L_KEYBOARD_ROW_THREE;
            if (layout == 2) {
                first = L_KEYBOARD_RU_ROW_ONE;
                second = L_KEYBOARD_RU_ROW_TWO;
                third = L_KEYBOARD_RU_ROW_THREE;
            } else if (layout == 3) {
                first = L_KEYBOARD_DE_ROW_ONE;
                second = L_KEYBOARD_DE_ROW_TWO;
                third = L_KEYBOARD_DE_ROW_THREE;
            } else if (layout == 4) {
                first = L_KEYBOARD_FR_ROW_ONE;
                second = L_KEYBOARD_FR_ROW_TWO;
                third = L_KEYBOARD_FR_ROW_THREE;
            } else if (layout == 5) {
                first = L_KEYBOARD_ES_ROW_ONE;
                second = L_KEYBOARD_ES_ROW_TWO;
                third = L_KEYBOARD_ES_ROW_THREE;
            }
            keyboard_row(first, first_row, sizeof(first_row) / sizeof(first_row[0]), highlights);
            keyboard_row(second, second_row, sizeof(second_row) / sizeof(second_row[0]), highlights);
            keyboard_row(third, third_row, sizeof(third_row) / sizeof(third_row[0]), highlights);
        }
        setting_control(INSTALLER_KEYBOARD_LAYOUT, selections, focused);
    }
}

static void network_status(Clay_String name, Clay_String status)
{
    CLAY_AUTO_ID({.layout = {.layoutDirection = CLAY_TOP_TO_BOTTOM, .childGap = 2}}) {
        CLAY_TEXT(name, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                         .textColor = {25, 25, 28, 255}});
        CLAY_TEXT(status, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                           .textColor = {100, 100, 106, 255}});
    }
}

static void network_preview(void)
{
    const Clay_String networks[] = {
        CLAY_STRING(L_NETWORK_ONE), CLAY_STRING(L_NETWORK_TWO), CLAY_STRING(L_NETWORK_THREE),
        CLAY_STRING(L_NETWORK_FOUR), CLAY_STRING(L_NETWORK_FIVE),
    };
    CLAY(CLAY_ID("NetworkArea"), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
                   .padding = {.top = 20, .bottom = 20},
                   .childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER}},
    }) {
        CLAY(CLAY_ID("NetworkPanel"), {
            .layout = {.sizing = {CLAY_SIZING_GROW(0, 850), CLAY_SIZING_FIT(0)},
                       .padding = CLAY_PADDING_ALL(16), .childGap = 18},
            .backgroundColor = {217, 217, 217, 255}, .cornerRadius = CLAY_CORNER_RADIUS(16),
        }) {
            CLAY_AUTO_ID({
                .layout = {.sizing = {CLAY_SIZING_PERCENT(0.35), CLAY_SIZING_GROW(0)},
                           .padding = CLAY_PADDING_ALL(12), .childGap = 14,
                           .layoutDirection = CLAY_TOP_TO_BOTTOM},
                .backgroundColor = {232, 232, 232, 255}, .cornerRadius = CLAY_CORNER_RADIUS(8),
            }) {
                CLAY_TEXT(CLAY_STRING(L_ACTIVE_CONNECTION), {.fontId = INSTALLER_BODY_FONT,
                          .fontSize = INSTALLER_BODY_SIZE, .textColor = {0, 0, 0, 255}});
                network_status(CLAY_STRING(L_ETHERNET), CLAY_STRING(L_NO_INTERNET));
                network_status(CLAY_STRING(L_WIFI), CLAY_STRING(L_NO_WIFI));
                CLAY_TEXT(CLAY_STRING(L_PROXY), {.fontId = INSTALLER_BODY_FONT,
                          .fontSize = INSTALLER_BODY_SIZE, .textColor = {0, 0, 0, 255}});
            }
            CLAY_AUTO_ID({
                .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                           .padding = CLAY_PADDING_ALL(12), .childGap = 5,
                           .layoutDirection = CLAY_TOP_TO_BOTTOM},
                .backgroundColor = {232, 232, 232, 255}, .cornerRadius = CLAY_CORNER_RADIUS(8),
            }) {
                CLAY_TEXT(CLAY_STRING(L_NETWORK_EXAMPLE), {.fontId = INSTALLER_SMALL_FONT,
                          .fontSize = INSTALLER_SMALL_SIZE, .textColor = {100, 100, 106, 255}});
                for (int i = 0; i < 5; ++i) {
                    CLAY_AUTO_ID({
                        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                                   .padding = {.left = 10, .right = 10, .top = 5, .bottom = 5}},
                        .backgroundColor = {217, 217, 217, 255}, .cornerRadius = CLAY_CORNER_RADIUS(5),
                    }) {
                        CLAY_AUTO_ID({
                            .layout = {.sizing = {CLAY_SIZING_FIXED(26), CLAY_SIZING_FIXED(28)}},
                            .custom = {.customData = (void *)2},
                        }) {}
                        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIXED(8), CLAY_SIZING_FIXED(1)}}}) {}
                        network_status(networks[i], CLAY_STRING(L_NETWORK_SECURED));
                        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}}}) {}
                        CLAY_AUTO_ID({
                            .layout = {.padding = {.left = 12, .right = 12, .top = 3, .bottom = 3},
                                       .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
                            .backgroundColor = {235, 235, 235, 255},
                            .cornerRadius = CLAY_CORNER_RADIUS(6),
                        }) {
                            CLAY_TEXT(CLAY_STRING(L_CONNECT), {.fontId = INSTALLER_SMALL_FONT,
                                      .fontSize = INSTALLER_SMALL_SIZE, .textColor = {100, 100, 106, 255}});
                        }
                    }
                }
            }
        }
    }
}

static void progress_indicator(InstallerPage page)
{
    CLAY(CLAY_ID("Progress"), {
        .layout = {.padding = {.left = 8, .right = 8, .top = 5, .bottom = 5}, .childGap = 5},
        .backgroundColor = {217, 217, 217, 255}, .cornerRadius = CLAY_CORNER_RADIUS(10),
    }) {
        for (int step = 0; step < 11; ++step) {
            CLAY_AUTO_ID({
                .layout = {.sizing = {CLAY_SIZING_FIXED(7), CLAY_SIZING_FIXED(7)}},
                .backgroundColor = step == (int)page - 1 ? (Clay_Color){0, 128, 128, 255}
                                                         : (Clay_Color){108, 108, 108, 255},
                .cornerRadius = CLAY_CORNER_RADIUS(4),
            }) {}
        }
    }
}

static void storage_card(InstallerAction action, Clay_String title, Clay_String detail,
                         float selected, InstallerAction focused)
{
    bool has_focus = action == focused;
    Clay_Color fill = {242 - 16 * selected, 244 - 3 * selected, 244 - 4 * selected, 255};
    Clay_Color outline = has_focus ? (Clay_Color){0, 128, 128, 255} : (Clay_Color){218, 223, 223, 255};
    CLAY(action_id(action), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}, .padding = CLAY_PADDING_ALL(1)},
        .backgroundColor = outline, .cornerRadius = CLAY_CORNER_RADIUS(10),
    }) {
        CLAY_AUTO_ID({
            .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(76)},
                       .padding = {.left = 16, .right = 16}, .childGap = 14,
                       .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
            .backgroundColor = fill, .cornerRadius = CLAY_CORNER_RADIUS(9),
        }) {
            CLAY_AUTO_ID({
                .layout = {.sizing = {CLAY_SIZING_FIXED(20), CLAY_SIZING_FIXED(20)},
                           .childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER}},
                .backgroundColor = {139 - 139 * selected, 151 - 23 * selected, 151 - 23 * selected, 255},
                .cornerRadius = CLAY_CORNER_RADIUS(10),
            }) {
                CLAY_AUTO_ID({
                    .layout = {.sizing = {CLAY_SIZING_FIXED(14), CLAY_SIZING_FIXED(14)},
                               .childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER}},
                    .backgroundColor = fill, .cornerRadius = CLAY_CORNER_RADIUS(7),
                }) {
                    if (selected > 0.01f) {
                        CLAY_AUTO_ID({
                            .layout = {.sizing = {CLAY_SIZING_FIXED(8), CLAY_SIZING_FIXED(8)}},
                            .backgroundColor = {0, 128, 128, 255 * selected},
                            .cornerRadius = CLAY_CORNER_RADIUS(4),
                        }) {}
                    }
                }
            }
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                                      .layoutDirection = CLAY_TOP_TO_BOTTOM, .childGap = 3}}) {
                CLAY_TEXT(title, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                  .textColor = {0, 0, 0, 255}});
                CLAY_TEXT(detail, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                   .textColor = {101, 111, 115, 255}});
            }
        }
    }
}

static void storage_preview(const InstallerSelections *selections, InstallerAction focused)
{
    CLAY(CLAY_ID("StorageContent"), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
                   .padding = {.top = 24}, .childGap = 12, .layoutDirection = CLAY_TOP_TO_BOTTOM},
    }) {
        CLAY_TEXT(CLAY_STRING(L_DRIVES), {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                        .textColor = {0, 0, 0, 255}});
        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}, .childGap = 12}}) {
            storage_card(INSTALLER_DISK_ONE, CLAY_STRING(L_DISK_ONE), CLAY_STRING(L_DISK_ONE_DETAIL),
                         selections->storage_highlights[0], focused);
            storage_card(INSTALLER_DISK_TWO, CLAY_STRING(L_DISK_TWO), CLAY_STRING(L_DISK_TWO_DETAIL),
                         selections->storage_highlights[1], focused);
        }
        CLAY_TEXT(CLAY_STRING(L_INSTALL_METHOD), {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                                 .textColor = {0, 0, 0, 255}});
        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}, .childGap = 12}}) {
            storage_card(INSTALLER_METHOD_ERASE, CLAY_STRING(L_ERASE_DISK), CLAY_STRING(L_ERASE_DETAIL),
                         selections->storage_highlights[2], focused);
            storage_card(INSTALLER_METHOD_MANUAL, CLAY_STRING(L_MANUAL_PARTITION), CLAY_STRING(L_MANUAL_DETAIL),
                         selections->storage_highlights[3], focused);
        }
        if (selections->disk < 0 || selections->disk_method < 0) {
            CLAY_TEXT(CLAY_STRING(L_CHOOSE_DISK_METHOD), {.fontId = INSTALLER_SMALL_FONT,
                      .fontSize = INSTALLER_SMALL_SIZE, .textColor = {101, 111, 115, 255}});
        }
    }
}

static void account_field(InstallerAction action, Clay_String label, const AccountField *field,
                          InstallerAction focused)
{
    bool active = action == focused;
    Clay_String before = {.chars = field->before, .length = (int32_t)SDL_strlen(field->before)};
    Clay_String selection = {.chars = field->selection, .length = (int32_t)SDL_strlen(field->selection)};
    Clay_String after = {.chars = field->after, .length = (int32_t)SDL_strlen(field->after)};
    CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                             .childGap = 6, .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
        CLAY_TEXT(label, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                          .textColor = {49, 59, 61, 255}});
        CLAY(action_id(action), {
            .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}, .padding = CLAY_PADDING_ALL(1)},
            .backgroundColor = active ? (Clay_Color){0, 128, 128, 255} : (Clay_Color){210, 218, 218, 255},
            .cornerRadius = CLAY_CORNER_RADIUS(7),
        }) {
            CLAY_AUTO_ID({
                .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(38)},
                           .padding = {.left = 10, .right = 10},
                           .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
                .backgroundColor = {247, 249, 249, 255}, .cornerRadius = CLAY_CORNER_RADIUS(6),
            }) {
                if (before.length) {
                    CLAY_TEXT(before, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                       .textColor = {0, 0, 0, 255}, .wrapMode = CLAY_TEXT_WRAP_NONE});
                }
                if (selection.length) {
                    CLAY_AUTO_ID({.layout = {.childAlignment = {.y = CLAY_ALIGN_Y_CENTER}},
                                  .backgroundColor = active ? (Clay_Color){180, 218, 216, 255}
                                                            : (Clay_Color){247, 249, 249, 255}}) {
                        CLAY_TEXT(selection, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                             .textColor = {0, 0, 0, 255}, .wrapMode = CLAY_TEXT_WRAP_NONE});
                    }
                } else if (active) {
                    CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_FIXED(1), CLAY_SIZING_FIXED(20)}},
                                  .backgroundColor = {0, 128, 128, 255}}) {}
                }
                if (after.length) {
                    CLAY_TEXT(after, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                      .textColor = {0, 0, 0, 255}, .wrapMode = CLAY_TEXT_WRAP_NONE});
                }
            }
        }
    }
}

static void account_form(const InstallerSelections *selections, InstallerAction focused)
{
    const Account *account = &selections->account;
    AccountValidation validation = account_validate(account);
    Clay_String message = CLAY_STRING(L_ACCOUNT_INCOMPLETE);
    if (validation == ACCOUNT_BAD_USERNAME) message = CLAY_STRING(L_ACCOUNT_USERNAME_ERROR);
    CLAY(CLAY_ID("AccountContent"), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0, 420), CLAY_SIZING_GROW(0)},
                   .padding = {.top = 24}, .childGap = 14, .layoutDirection = CLAY_TOP_TO_BOTTOM},
    }) {
        account_field(INSTALLER_ACCOUNT_USERNAME, CLAY_STRING(L_ACCOUNT_USERNAME),
                      &account->fields[ACCOUNT_USERNAME], focused);
        account_field(INSTALLER_ACCOUNT_PASSWORD, CLAY_STRING(L_ACCOUNT_PASSWORD),
                      &account->fields[ACCOUNT_PASSWORD], focused);
        if (validation != ACCOUNT_VALID) {
            CLAY_TEXT(message, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                .textColor = {101, 111, 115, 255}});
        }
    }
}

static Clay_String review_string(const char *text)
{
    return (Clay_String){.chars = text, .length = (int32_t)SDL_strlen(text)};
}

static void review_item(Clay_String label, Clay_String value, Clay_String detail)
{
    CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                             .childGap = 2, .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
        CLAY_TEXT(label, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                          .textColor = {101, 111, 115, 255}});
        CLAY_TEXT(value, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                          .textColor = {0, 0, 0, 255}});
        if (detail.length) {
            CLAY_TEXT(detail, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                               .textColor = {101, 111, 115, 255}});
        }
    }
}

static void storage_review(const InstallerSelections *selections)
{
    Clay_String disk = selections->disk == 0 ? CLAY_STRING(L_DISK_ONE) : CLAY_STRING(L_DISK_TWO);
    Clay_String disk_detail = selections->disk == 0 ? CLAY_STRING(L_DISK_ONE_DETAIL) : CLAY_STRING(L_DISK_TWO_DETAIL);
    Clay_String method = selections->disk_method == 0 ? CLAY_STRING(L_ERASE_DISK) : CLAY_STRING(L_MANUAL_PARTITION);
    Clay_String plan = selections->disk_method == 0 ? CLAY_STRING(L_REVIEW_ERASE) : CLAY_STRING(L_REVIEW_MANUAL);
    const char *region = selections->regions.selected >= 0
                             ? selections->regions.entries[selections->regions.selected].name : L_NOT_SELECTED;
    Clay_String password = selections->account.fields[ACCOUNT_PASSWORD].text[0]
                               ? CLAY_STRING(L_PASSWORD_SET) : CLAY_STRING(L_PASSWORD_NOT_SET);
    Clay_String none = {0};
    CLAY(CLAY_ID("ReviewContent"), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
                   .padding = {.top = 20}, .childGap = 12, .layoutDirection = CLAY_TOP_TO_BOTTOM},
    }) {
        CLAY_AUTO_ID({
            .layout = {.sizing = {CLAY_SIZING_GROW(0, 800), CLAY_SIZING_FIT(0)},
                       .padding = CLAY_PADDING_ALL(16), .childGap = 20},
            .backgroundColor = {242, 244, 244, 255}, .cornerRadius = CLAY_CORNER_RADIUS(10),
        }) {
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                                     .childGap = 9, .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
                review_item(CLAY_STRING(L_REGION), review_string(installer_option_labels[0][selections->selected[0]]), none);
                review_item(CLAY_STRING(L_SUBREGION), review_string(region), none);
                review_item(CLAY_STRING(L_LANGUAGE), review_string(installer_option_labels[1][selections->selected[1]]), none);
                review_item(CLAY_STRING(L_TIME_ZONE), review_string(installer_option_labels[2][selections->selected[2]]), none);
                review_item(CLAY_STRING(L_KEYBOARD_VALUE_LABEL), review_string(installer_option_labels[3][selections->selected[3]]), none);
            }
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                                     .childGap = 9, .layoutDirection = CLAY_TOP_TO_BOTTOM}}) {
                review_item(CLAY_STRING(L_REVIEW_DISK), disk, disk_detail);
                review_item(CLAY_STRING(L_REVIEW_METHOD), method, plan);
                review_item(CLAY_STRING(L_REVIEW_ACCOUNT), review_string(selections->account.fields[ACCOUNT_USERNAME].review), none);
                review_item(CLAY_STRING(L_REVIEW_PASSWORD), password, none);
                review_item(CLAY_STRING(L_REVIEW_NETWORK), CLAY_STRING(L_NETWORK_NOT_CONFIGURED), none);
            }
        }
        CLAY_TEXT(CLAY_STRING(L_PREVIEW_ONLY), {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                              .textColor = {101, 111, 115, 255}});
    }
}

static Clay_RenderCommandArray installation_progress(const InstallerSelections *selections,
                                                      InstallerAction focused, float hover,
                                                      InstallerAction pressed)
{
    bool complete = selections->install_progress >= 1.0f;
    Clay_String label = complete ? CLAY_STRING(L_INSTALL_COMPLETE) : CLAY_STRING(L_INSTALLING);
    Clay_String percent = {.chars = selections->install_percent,
                           .length = (int32_t)SDL_strlen(selections->install_percent)};
    Clay_BeginLayout();
    CLAY(CLAY_ID("InstallProgressWindow"), {
        .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
                   .padding = {.left = 40, .right = 40, .bottom = 32},
                   .layoutDirection = CLAY_TOP_TO_BOTTOM, .childAlignment = {.x = CLAY_ALIGN_X_CENTER}},
    }) {
        CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)}}}) {}
        CLAY(CLAY_ID("InstallProgress"), {
            .layout = {.sizing = {CLAY_SIZING_GROW(0, 800), CLAY_SIZING_FIT(0)},
                       .childGap = 12, .layoutDirection = CLAY_TOP_TO_BOTTOM},
        }) {
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                                      .childAlignment = {.y = CLAY_ALIGN_Y_CENTER}}}) {
                CLAY_TEXT(label, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                  .textColor = {0, 0, 0, 255}});
                CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}}}) {}
                CLAY_TEXT(percent, {.fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                                    .textColor = {0, 128, 128, 255}});
            }
            CLAY(CLAY_ID("InstallProgressTrack"), {
                .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIXED(10)}},
                .backgroundColor = {222, 230, 230, 255}, .cornerRadius = CLAY_CORNER_RADIUS(5),
            }) {
                if (selections->install_progress > 0) {
                    CLAY(CLAY_ID("InstallProgressFill"), {
                        .layout = {.sizing = {CLAY_SIZING_PERCENT(selections->install_progress), CLAY_SIZING_GROW(0)}},
                        .backgroundColor = {0, 128, 128, 255}, .cornerRadius = CLAY_CORNER_RADIUS(5),
                    }) {}
                }
            }
            CLAY_TEXT(CLAY_STRING(L_INSTALL_PREVIEW), {.fontId = INSTALLER_SMALL_FONT,
                      .fontSize = INSTALLER_SMALL_SIZE, .textColor = {101, 111, 115, 255}});
            if (complete) {
                CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                                          .childAlignment = {.x = CLAY_ALIGN_X_RIGHT}}}) {
                    action_button(INSTALLER_PRIMARY, CLAY_STRING(L_CLOSE), focused, hover, pressed, true);
                }
            }
        }
    }
    return Clay_EndLayout(0);
}

Clay_RenderCommandArray installer_layout(InstallerPage page, InstallerAction focused,
                                         float primary_hover, float secondary_hover, InstallerAction pressed,
                                         const InstallerSelections *selections, const float *key_highlights,
                                         const GlobeState *globe)
{
    if (page == INSTALLER_PROGRESS) {
        return installation_progress(selections, focused, primary_hover, pressed);
    }
    bool welcome = page == INSTALLER_WELCOME;
    Clay_String titles[] = {CLAY_STRING(L_WELCOME_TITLE), CLAY_STRING(L_SETUP_TITLE),
                            CLAY_STRING(L_KEYBOARD_TITLE), CLAY_STRING(L_NETWORK_TITLE),
                            CLAY_STRING(L_DISK_TITLE), CLAY_STRING(L_ACCOUNT_TITLE), CLAY_STRING(L_REVIEW_TITLE)};
    Clay_String descriptions[] = {CLAY_STRING(L_WELCOME_DESCRIPTION), CLAY_STRING(L_SETUP_DESCRIPTION),
                                  CLAY_STRING(L_KEYBOARD_DESCRIPTION), CLAY_STRING(L_NETWORK_DESCRIPTION),
                                  CLAY_STRING(L_DISK_DESCRIPTION), CLAY_STRING(L_ACCOUNT_DESCRIPTION),
                                  CLAY_STRING(L_REVIEW_DESCRIPTION)};
    Clay_BeginLayout();
    CLAY(CLAY_ID("Window"), {
        .layout = {
            .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)},
            .padding = CLAY_PADDING_ALL(14),
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
    }) {
        CLAY(CLAY_ID("Top"), {
            .layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}},
        }) {
            CLAY(CLAY_ID("Intro"), {
                .layout = {
                    .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                    .childGap = 2,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                },
            }) {
                CLAY_TEXT(titles[page], {
                    .fontId = INSTALLER_TITLE_FONT, .fontSize = INSTALLER_TITLE_SIZE,
                    .textColor = welcome ? (Clay_Color){255, 255, 255, 255} : (Clay_Color){0, 0, 0, 255},
                });
                CLAY_TEXT(descriptions[page], {
                    .fontId = INSTALLER_BODY_FONT, .fontSize = INSTALLER_BODY_SIZE,
                    .textColor = welcome ? (Clay_Color){255, 255, 255, 255} : (Clay_Color){0, 0, 0, 255},
                });
            }
            CLAY(CLAY_ID("Logo"), {
                .layout = {.layoutDirection = CLAY_TOP_TO_BOTTOM, .childAlignment = {.x = CLAY_ALIGN_X_CENTER}},
            }) {
                CLAY(CLAY_ID("LogoMark"), {
                    .layout = {.sizing = {CLAY_SIZING_FIXED(32), CLAY_SIZING_FIXED(36)}},
                    .custom = {.customData = (void *)1},
                }) {}
                CLAY_TEXT(CLAY_STRING("L D"), {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                               .textColor = {0, 0, 0, 255}});
            }
        }
        if (page == INSTALLER_SETUP) {
            CLAY(CLAY_ID("Fields"), {
                .layout = {.padding = {.top = 30}, .childGap = 18, .layoutDirection = CLAY_TOP_TO_BOTTOM},
            }) {
                setting_field(CLAY_STRING(L_REGION), INSTALLER_REGION, selections, focused);
                region_control(selections, focused);
                setting_field(CLAY_STRING(L_LANGUAGE), INSTALLER_LANGUAGE, selections, focused);
                setting_field(CLAY_STRING(L_TIME_ZONE), INSTALLER_TIME_ZONE, selections, focused);
            }
            CLAY(CLAY_ID("GlobePanel"), {
                .layout = {.sizing = {CLAY_SIZING_FIXED(400), CLAY_SIZING_FIT(0)},
                           .childGap = 8, .layoutDirection = CLAY_TOP_TO_BOTTOM,
                           .childAlignment = {.x = CLAY_ALIGN_X_CENTER}},
                .floating = {.attachTo = CLAY_ATTACH_TO_ROOT, .zIndex = 1, .offset = {535, 100}},
            }) {
                CLAY(CLAY_ID("Globe"), {
                    .layout = {.sizing = {CLAY_SIZING_FIXED(340), CLAY_SIZING_FIXED(340)}},
                    .custom = {.customData = (void *)11},
                }) {}
                const char *caption = globe->selected ? globe->location : L_GLOBE_HINT;
                Clay_String caption_text = {.chars = caption, .length = (int32_t)SDL_strlen(caption)};
                CLAY_TEXT(caption_text, {.fontId = INSTALLER_SMALL_FONT, .fontSize = INSTALLER_SMALL_SIZE,
                                        .textColor = {105, 113, 120, 255}});
            }
        }
        if (page == INSTALLER_KEYBOARD) {
            keyboard_preview(selections, focused, key_highlights);
        } else if (page == INSTALLER_NETWORK) {
            network_preview();
        } else if (page == INSTALLER_DISK) {
            storage_preview(selections, focused);
        } else if (page == INSTALLER_ACCOUNT) {
            account_form(selections, focused);
        } else if (page == INSTALLER_DISK_REVIEW) {
            storage_review(selections);
        } else {
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0)}}}) {}
        }
        CLAY(CLAY_ID("Actions"), {
            .layout = {
                .sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)},
                .childGap = 8, .childAlignment = {.y = CLAY_ALIGN_Y_CENTER},
            },
        }) {
            if (!welcome) {
                progress_indicator(page);
            }
            CLAY_AUTO_ID({.layout = {.sizing = {CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(0)}}}) {}
            if (!welcome) {
                action_button(INSTALLER_SECONDARY, CLAY_STRING(L_BACK), focused, secondary_hover, pressed, true);
            }
            action_button(INSTALLER_PRIMARY, page == INSTALLER_DISK_REVIEW ? CLAY_STRING(L_CONFIRM_INSTALL) : CLAY_STRING(L_CONTINUE),
                          focused, primary_hover, pressed,
                          (page != INSTALLER_DISK || (selections->disk >= 0 && selections->disk_method >= 0)) &&
                          (page != INSTALLER_ACCOUNT || account_validate(&selections->account) == ACCOUNT_VALID));
        }
    }
    return Clay_EndLayout(0);
}

InstallerAction installer_action_at(float x, float y, InstallerPage page, const InstallerSelections *selections)
{
    InstallerAction open = selections->open;
    if (open != INSTALLER_NO_ACTION) {
        int option_count = open == INSTALLER_SUBREGION
                           ? SDL_min(REGION_VISIBLE, selections->regions.match_count - selections->regions.offset)
                           : INSTALLER_COUNTRY_COUNT;
        for (int i = 0; i < option_count; ++i) {
            InstallerAction option = INSTALLER_OPTION_FIRST + i;
            Clay_ElementData element = Clay_GetElementData(action_id(option));
            Clay_BoundingBox box = element.boundingBox;
            if (element.found && x >= box.x && x < box.x + box.width &&
                y >= box.y && y < box.y + box.height) {
                return option;
            }
        }
    }
    const InstallerAction actions[] = {INSTALLER_REGION, INSTALLER_SUBREGION, INSTALLER_LANGUAGE, INSTALLER_TIME_ZONE,
                                       INSTALLER_KEYBOARD_LAYOUT, INSTALLER_DISK_ONE, INSTALLER_DISK_TWO,
                                       INSTALLER_METHOD_ERASE, INSTALLER_METHOD_MANUAL,
                                       INSTALLER_ACCOUNT_USERNAME, INSTALLER_ACCOUNT_PASSWORD,
                                       INSTALLER_SECONDARY, INSTALLER_PRIMARY};
    for (size_t i = 0; i < sizeof(actions) / sizeof(actions[0]); ++i) {
        if ((actions[i] >= INSTALLER_REGION && actions[i] <= INSTALLER_TIME_ZONE && page != INSTALLER_SETUP) ||
            (actions[i] == INSTALLER_SUBREGION && page != INSTALLER_SETUP) ||
            (actions[i] == INSTALLER_KEYBOARD_LAYOUT && page != INSTALLER_KEYBOARD) ||
            (actions[i] >= INSTALLER_DISK_ONE && actions[i] <= INSTALLER_METHOD_MANUAL && page != INSTALLER_DISK) ||
            (actions[i] >= INSTALLER_ACCOUNT_USERNAME && actions[i] <= INSTALLER_ACCOUNT_PASSWORD &&
             page != INSTALLER_ACCOUNT) ||
            (actions[i] == INSTALLER_PRIMARY && page == INSTALLER_DISK &&
             (selections->disk < 0 || selections->disk_method < 0)) ||
            (actions[i] == INSTALLER_PRIMARY && page == INSTALLER_ACCOUNT &&
             account_validate(&selections->account) != ACCOUNT_VALID) ||
            (actions[i] == INSTALLER_PRIMARY && page == INSTALLER_PROGRESS && selections->install_progress < 1.0f) ||
            (actions[i] == INSTALLER_SECONDARY && (page == INSTALLER_WELCOME || page == INSTALLER_PROGRESS))) {
            continue;
        }
        Clay_ElementData element = Clay_GetElementData(action_id(actions[i]));
        Clay_BoundingBox box = element.boundingBox;
        if (element.found && x >= box.x && x < box.x + box.width &&
            y >= box.y && y < box.y + box.height) {
            return actions[i];
        }
    }
    return INSTALLER_NO_ACTION;
}
