#pragma once

#include <M5GFX.h>
#include <vector>

namespace radarBoard {

#ifdef RADAR_T_DECK_PLUS
constexpr bool kHasExternalDisplay = false;
constexpr bool kHasPsram = true;
constexpr char kSettingsKey = 's';
constexpr char kViewKey = 'v';
constexpr char kUpKey = 'w';
constexpr char kDownKey = 'x';
constexpr char kDecreaseKey = 'a';
constexpr char kIncreaseKey = 'd';
constexpr char kWifiCancelKey = '\x1b';
constexpr const char* kSettingsHint = "W/X:nav  A/D:change  S:save";
constexpr const char* kStatusHint = "V:view  A/D:threshold  S:settings";
constexpr const char* kWifiListHint = "W/X:nav  Enter:select  Ball:back";
constexpr const char* kWifiPasswordHint = "Enter: conectar   Trackball: cancelar";
constexpr const char* kWifiEmptyHint = "Any key:rescan  Ball:back";
constexpr bool wifiConfirm(char key) { return key == '\r'; }
#else
constexpr bool kHasExternalDisplay = true;
constexpr bool kHasPsram = false;
constexpr char kSettingsKey = '`';
constexpr char kViewKey = '.';
constexpr char kUpKey = ';';
constexpr char kDownKey = '.';
constexpr char kDecreaseKey = ',';
constexpr char kIncreaseKey = '/';
constexpr char kWifiCancelKey = '`';
constexpr const char* kSettingsHint = ";/.:nav  ,//:change  `:save";
constexpr const char* kStatusHint = ".:view  ,//:threshold  `:settings";
constexpr const char* kWifiListHint = ";/.:nav  Enter or /:select  `:cancel";
constexpr const char* kWifiPasswordHint = "Enter ou /: conectar   `: cancelar";
constexpr const char* kWifiEmptyHint = "Any key:rescan  `:cancel";
constexpr bool wifiConfirm(char key) { return key == '\r' || key == '/'; }
#endif

struct Battery {
    int level;
    bool charging;
};

struct DisplaySize {
    int width;
    int height;
};

bool begin();
DisplaySize statusDisplaySize();
void showStatusMessage(const char* message);
void presentStatus(M5Canvas& canvas);
void presentRadar(M5Canvas& radar, M5Canvas& status);
std::vector<char> readKeys();
void setBrightness(uint8_t percent);
Battery battery();

}
