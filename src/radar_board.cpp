#include "radar_board.h"
#include <Arduino.h>

#ifdef RADAR_T_DECK_PLUS

#include <Wire.h>
#include <lgfx/v1/panel/Panel_ST7789.hpp>

namespace {

constexpr int kPeripheralPower = 10;
constexpr int kLcdCs = 12;
constexpr int kLcdDc = 11;
constexpr int kLcdBacklight = 42;
constexpr int kSpiSck = 40;
constexpr int kSpiMosi = 41;
constexpr int kSpiMiso = 38;
constexpr int kSdCs = 39;
constexpr int kLoraCs = 9;
constexpr int kKeyboardSda = 18;
constexpr int kKeyboardScl = 8;
constexpr uint8_t kKeyboardAddress = 0x55;
constexpr int kTrackballButton = 0;
constexpr int kBatteryAdc = 4;

class DeckPanel : public lgfx::Panel_ST7789 {
protected:
    const uint8_t* getInitCommands(uint8_t list) const override {
        // Match the ST7789 command order in LilyGoLib's TDeckDisplayConfig.
        static constexpr uint8_t commands[] = {
            CMD_SWRESET, CMD_INIT_DELAY, 120,
            CMD_SLPOUT, CMD_INIT_DELAY, 120,
            CMD_NORON, 0,
            CMD_MADCTL, 1, MAD_RGB,
            CMD_COLMOD, 1, RGB565_2BYTE,
            CMD_PORCTRL, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33,
            CMD_GCTRL, 1, 0x75,
            CMD_VCOMS, 1, 0x1A,
            CMD_LCMCTRL, 1, 0x2C,
            CMD_VDVVRHEN, 1, 0x01,
            CMD_VRHS, 1, 0x13,
            CMD_VDVSET, 1, 0x20,
            CMD_FRCTR2, 1, 0x0F,
            CMD_PVGAMCTRL, 14, 0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38,
                                0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30,
            CMD_NVGAMCTRL, 14, 0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37,
                                0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x3E,
            CMD_INVON, 0,
            CMD_CASET, 4, 0x00, 0x00, 0x00, 0xEF,
            CMD_RASET, 4 | CMD_INIT_DELAY, 0x00, 0x00, 0x01, 0x3F, 120,
            CMD_DISPON, CMD_INIT_DELAY, 120,
            0xFF, 0xFF
        };
        return list == 0 ? commands : nullptr;
    }

    uint8_t getMadCtl(uint8_t rotation) const override {
        return lgfx::Panel_ST7789::getMadCtl(rotation) & ~(MAD_ML | MAD_MH);
    }
};

class DeckDisplay : public lgfx::LGFX_Device {
public:
    DeckDisplay() {
        auto bus = bus_.config();
        bus.spi_host = SPI2_HOST;
        bus.freq_write = 40000000;
        bus.freq_read = 20000000;
        bus.spi_3wire = false;
        bus.pin_sclk = kSpiSck;
        bus.pin_mosi = kSpiMosi;
        bus.pin_miso = kSpiMiso;
        bus.pin_dc = kLcdDc;
        bus_.config(bus);

        auto panel = panel_.config();
        panel.pin_cs = kLcdCs;
        panel.pin_rst = -1;
        panel.memory_width = panel.panel_width = 240;
        panel.memory_height = panel.panel_height = 320;
        panel.readable = false;
        panel.invert = true;
        panel.rgb_order = true;
        panel.bus_shared = true;
        panel_.config(panel);
        panel_.setBus(&bus_);
        setPanel(&panel_);
    }

private:
    DeckPanel panel_;
    lgfx::Bus_SPI bus_;
};

}

namespace radarBoard {

lgfx::LGFX_Device& statusDisplay() {
    static DeckDisplay display;
    return display;
}

lgfx::LGFX_Device& radarDisplay() {
    return statusDisplay();
}

bool begin() {
    pinMode(kPeripheralPower, OUTPUT);
    digitalWrite(kPeripheralPower, HIGH);

    for (int cs : {kLcdCs, kSdCs, kLoraCs}) {
        pinMode(cs, OUTPUT);
        digitalWrite(cs, HIGH);
    }
    pinMode(kSpiMiso, INPUT_PULLUP);
    pinMode(kLcdBacklight, OUTPUT);
    digitalWrite(kLcdBacklight, LOW);

    delay(500); // Allow the peripheral supply and keyboard to stabilize.
    Serial.printf("[T-Deck Plus] boot, PSRAM: %u bytes\n", ESP.getPsramSize());

    auto& display = statusDisplay();
    if (!display.init()) return false;
    display.setRotation(1);
    display.fillScreen(TFT_BLACK);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString("T-Deck Plus: Starting Wi-Fi CSI", 8, 8);
    setBrightness(100);
    Serial.println("[T-Deck Plus] LCD initialization sent");

    pinMode(kTrackballButton, INPUT_PULLUP);
    analogSetPinAttenuation(kBatteryAdc, ADC_11db);
    if (!Wire.begin(kKeyboardSda, kKeyboardScl, 100000)) {
        Serial.println("[T-Deck Plus] I2C initialization failed");
    }
    Wire.setTimeOut(10);
    return true;
}

std::vector<char> readKeys() {
    static uint32_t lastPoll = 0;
    static bool buttonDown = false;

    const uint32_t now = millis();
    if (now - lastPoll < 10) return {};
    lastPoll = now;

    const bool pressed = digitalRead(kTrackballButton) == LOW;
    const bool clicked = pressed && !buttonDown;
    buttonDown = pressed;
    if (clicked) return {kWifiCancelKey};

    if (Wire.requestFrom(kKeyboardAddress, static_cast<uint8_t>(1)) != 1) return {};
    const int key = Wire.read();
    if (key <= 0) return {};
    return {static_cast<char>(key)};
}

void setBrightness(uint8_t percent) {
    // After enable the driver starts at level 16. Each pulse steps down.
    constexpr int maxLevel = 16;
    static int currentLevel = 0;
    if (currentLevel == 0) {
        digitalWrite(kLcdBacklight, HIGH);
        delayMicroseconds(30);
        currentLevel = maxLevel;
    }

    const int level = (percent * maxLevel + 99) / 100;
    const int pulses = (maxLevel + currentLevel - level) % maxLevel;
    for (int i = 0; i < pulses; ++i) {
        digitalWrite(kLcdBacklight, LOW);
        delayMicroseconds(1);
        digitalWrite(kLcdBacklight, HIGH);
        delayMicroseconds(1);
    }
    currentLevel = level;
}

Battery battery() {
    static uint32_t lastRead = 0;
    static int level = -1;
    const uint32_t now = millis();
    if (lastRead == 0 || now - lastRead >= 1000) {
        lastRead = now;
        const int millivolts = 2 * analogReadMilliVolts(kBatteryAdc);
        // Approximate the Li-ion charge level from the divided voltage.
        level = millivolts < 3000 ? -1 : constrain(map(millivolts, 3300, 4200, 0, 100), 0, 100);
    }
    return {level, false};
}

}

#else

#include <M5Cardputer.h>
#include "ext_panel.h"

namespace radarBoard {

lgfx::LGFX_Device& statusDisplay() {
    return M5Cardputer.Display;
}

lgfx::LGFX_Device& radarDisplay() {
    static LGFX_ExtILI9341 display;
    return display;
}

bool begin() {
    M5Cardputer.begin(M5.config(), true);
    statusDisplay().setRotation(1);
    statusDisplay().fillScreen(TFT_BLACK);

    auto& display = radarDisplay();
    display.init();
    display.setRotation(7);
    display.fillScreen(TFT_BLACK);
    return true;
}

std::vector<char> readKeys() {
    M5Cardputer.update();
    auto& keyboard = M5Cardputer.Keyboard;
    if (!keyboard.isChange() || !keyboard.isPressed()) return {};
    const auto& state = keyboard.keysState();
    auto keys = state.word;
    if (state.del) keys.push_back('\b');
    if (state.enter) keys.push_back('\r');
    return keys;
}

void setBrightness(uint8_t percent) {
    M5Cardputer.Display.setBrightness(static_cast<uint8_t>(percent * 255 / 100));
}

Battery battery() {
    return {M5.Power.getBatteryLevel(), M5.Power.isCharging() == 1};
}

}

#endif
