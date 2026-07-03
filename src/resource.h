// resource.h - identifiers shared between C++ and the .rc script.
#pragma once

// ---- Resources -------------------------------------------------------------
#define IDI_APPICON              1
#define IDR_MENU_MAIN            141
#define IDR_MENU_SELECTION       142
#define IDR_ACCEL                134
#define IDB_TOOLBAR              200

// ---- Dialogs ---------------------------------------------------------------
#define IDD_OPTIONS              1000
#define IDD_ABOUT                1001

// ---- Command IDs (menu / toolbar / accelerators) ---------------------------
#define IDM_EXIT                 40001
#define IDM_ALWAYS_ON_TOP        40002
#define IDM_FOLLOW_MOUSE         40003
#define IDM_TRANSPARENT          40004
#define IDM_HIGHLIGHT            40005
#define IDM_GRID                 40006
#define IDM_ZOOM_IN              40007
#define IDM_ZOOM_OUT             40008
#define IDM_ZOOM_2X              40009
#define IDM_ZOOM_4X              40010
#define IDM_ZOOM_8X              40011
#define IDM_TOOLBAR              40012
#define IDM_STATUSBAR            40013
#define IDM_OPTIONS              40014
#define IDM_ABOUT                40015
#define IDM_COPY_ZOOMED          40016
#define IDM_COPY_SCREEN          40017
#define IDM_COPY_COLOR           40018
#define IDM_SAVE                 40019
#define IDM_FREEZE               40020
#define IDM_COLOR_RGB            40021
#define IDM_COLOR_HEX            40022
#define IDM_COLOR_HSL            40023
#define IDM_COORD_SCREEN         40024
#define IDM_COORD_WINDOW         40025
#define IDM_SMOOTH               40026
#define IDM_GRID_COLOR           40027
#define IDM_HOMEPAGE             40028
#define IDM_WHATS_THIS           40029
#define IDM_RESET_POI            40030

// Selection sub-commands
#define IDM_SEL_COPY_ORIG        40040
#define IDM_SEL_COPY_ZOOM        40041
#define IDM_SEL_SAVE             40042
#define IDM_SEL_ZOOMTO           40043
#define IDM_SEL_CANCEL           40044

// ---- Options dialog controls ----------------------------------------------
#define IDC_RGB                  1003
#define IDC_HEX                  1004
#define IDC_HSL                  1005
#define IDC_REFRESH              1006
#define IDC_REFRESH_SPIN         1007
#define IDC_GRID_SIZE            1018
#define IDC_GRID_SIZE_SPIN       1019
#define IDC_GRID_COLOR           1020
#define IDC_COORD_WINDOW         1021
#define IDC_SHOW_CURSOR          1011
#define IDC_SINGLE_INSTANCE      1013
#define IDC_TRANSPARENT          1022
#define IDC_SMOOTH               1023
#define IDC_HOTKEY_COLOR         1025
#define IDC_HOTKEY_BITMAP        1024
#define IDC_TRANSP_ALPHA         1026
#define IDC_TRANSP_ALPHA_SPIN    1027

// ---- About dialog controls -------------------------------------------------
#define IDC_ABOUT_ICON           1030
#define IDC_ABOUT_TITLE          1031
#define IDC_ABOUT_VERSION        1032
#define IDC_ABOUT_ORIGINAL       1033
#define IDC_ABOUT_LINK           1034
#define IDC_ABOUT_MODERN         1035

// ---- Status bar parts ------------------------------------------------------
#define SB_PART_COLOR            0
#define SB_PART_SWATCH           1
#define SB_PART_COORD            2
#define SB_PART_ZOOM             3
#define SB_PART_HINT             4

// ---- Timers ----------------------------------------------------------------
#define TIMER_REFRESH            1
