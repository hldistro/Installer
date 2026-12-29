#ifndef INSTALLER_UI_H
#define INSTALLER_UI_H

#include <clay.h>
#include <SDL3/SDL_scancode.h>
#include "regions.h"
#include "globe.h"
#include "account.h"
#include "backend.h"

typedef enum {
    INSTALLER_WELCOME,
    INSTALLER_SETUP,
    INSTALLER_KEYBOARD,
    INSTALLER_NETWORK,
    INSTALLER_DISK,
    INSTALLER_ACCOUNT,
    INSTALLER_DISK_REVIEW,
    INSTALLER_PROGRESS,
} InstallerPage;

typedef enum {
    INSTALLER_NO_ACTION,
    INSTALLER_SECONDARY,
    INSTALLER_PRIMARY,
    INSTALLER_REGION,
    INSTALLER_LANGUAGE,
    INSTALLER_TIME_ZONE,
    INSTALLER_KEYBOARD_LAYOUT,
    INSTALLER_SUBREGION,
    INSTALLER_OPTION_FIRST,
    INSTALLER_OPTION_LAST = INSTALLER_OPTION_FIRST + 6,
    INSTALLER_DISK_ONE,
    INSTALLER_DISK_TWO,
    INSTALLER_METHOD_ERASE,
    INSTALLER_METHOD_MANUAL,
    INSTALLER_ACCOUNT_USERNAME,
    INSTALLER_ACCOUNT_PASSWORD,
} InstallerAction;

typedef struct {
    InstallerAction open;
    InstallerAction visible_menu;
    float menu_progress;
    int selected[4];
    RegionList regions;
    InstallDisk disks[2];
    int disk_count;
    int install_state;
    char install_message[256];
    int disk;
    int disk_method;
    float storage_highlights[4];
    Account account;
    float install_progress;
    char install_percent[8];
} InstallerSelections;

typedef enum {
    INSTALLER_BODY_FONT,
    INSTALLER_TITLE_FONT,
    INSTALLER_LOGO_FONT,
    INSTALLER_SMALL_FONT,
    INSTALLER_FONT_COUNT,
} InstallerFont;

enum {
    INSTALLER_WIDTH = 960,
    INSTALLER_HEIGHT = 540,
    INSTALLER_COUNTRY_COUNT = 7,
    INSTALLER_ICON_COUNT = 10,
    INSTALLER_BODY_SIZE = 16,
    INSTALLER_TITLE_SIZE = 44,
    INSTALLER_LOGO_SIZE = 40,
    INSTALLER_SMALL_SIZE = 13,
};

Clay_RenderCommandArray installer_layout(InstallerPage page, InstallerAction focused,
                                         float primary_hover, float secondary_hover, InstallerAction pressed,
                                         const InstallerSelections *selections, const float *key_highlights,
                                         const GlobeState *globe);
InstallerAction installer_action_at(float x, float y, InstallerPage page, const InstallerSelections *selections);

#endif
