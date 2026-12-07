#include "radar_board.h"
#include <Arduino.h>

#ifdef RADAR_T_DECK_PLUS

#include <SPI.h>
#include <Wire.h>
#include <initializer_list>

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

constexpr int kNativeWidth = 240;
constexpr int kNativeHeight = 320;
constexpr int kDisplayWidth = kNativeHeight;
constexpr int kDisplayHeight = kNativeWidth;
const SPISettings kLcdSpi(40000000, MSBFIRST, SPI_MODE0);

void sendCommand(uint8_t command, std::initializer_list<uint8_t> parameters = {}) {
    SPI.beginTransaction(kLcdSpi);
    digitalWrite(kLcdCs, LOW);
    digitalWrite(kLcdDc, LOW);
    SPI.write(command);
    digitalWrite(kLcdDc, HIGH);
    for (uint8_t parameter : parameters) SPI.write(parameter);
    digitalWrite(kLcdCs, HIGH);
    SPI.endTransaction();
}

void setAddressWindow(int width, int height) {
    const int lastColumn = width - 1;
    const int lastRow = height - 1;
    sendCommand(0x2A, {0, 0, uint8_t(lastColumn >> 8), uint8_t(lastColumn)});
    sendCommand(0x2B, {0, 0, uint8_t(lastRow >> 8), uint8_t(lastRow)});
}

void initPanel() {
    // ST7789 settings from LilyGoLib, TDeckDisplayConfig.h (LilyGO, MIT).
    sendCommand(0x01);
    delay(120);
    sendCommand(0x11);
    delay(120);
    sendCommand(0x13);
    sendCommand(0x36, {0x00});
    sendCommand(0x3A, {0x55});
    sendCommand(0xB2, {0x0C, 0x0C, 0x00, 0x33, 0x33});
    sendCommand(0xB7, {0x75});
    sendCommand(0xBB, {0x1A});
    sendCommand(0xC0, {0x2C});
    sendCommand(0xC2, {0x01});
    sendCommand(0xC3, {0x13});
    sendCommand(0xC4, {0x20});
    sendCommand(0xC6, {0x0F});
    sendCommand(0xE0, {0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38,
                                0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30});
    sendCommand(0xE1, {0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37,
                                0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x3E});
    sendCommand(0x21);
    setAddressWindow(kNativeWidth, kNativeHeight);
    delay(120);
    sendCommand(0x29);
    delay(120);
    sendCommand(0x36, {0x60}); // Landscape, as in LilyGoLib.
}

}

namespace radarBoard {

DisplaySize statusDisplaySize() {
    return {kDisplayWidth, kDisplayHeight};
}

void presentStatus(M5Canvas& canvas) {
    setAddressWindow(canvas.width(), canvas.height());
    SPI.beginTransaction(kLcdSpi);
    digitalWrite(kLcdCs, LOW);
    digitalWrite(kLcdDc, LOW);
    SPI.write(0x2C);
    digitalWrite(kLcdDc, HIGH);

    // M5GFX 16-bit sprites store RGB565 in wire byte order.
    const auto* pixels = static_cast<const uint8_t*>(canvas.getBuffer());
    const int rowBytes = canvas.width() * sizeof(uint16_t);
    for (int row = 0; row < canvas.height(); ++row) {
        SPI.writeBytes(pixels + row * rowBytes, rowBytes);
    }
    digitalWrite(kLcdCs, HIGH);
    SPI.endTransaction();
}

void presentRadar(M5Canvas& radar, M5Canvas& status) {
    const float scale = static_cast<float>(status.width()) / radar.width();
    status.fillSprite(TFT_BLACK);
    radar.pushRotateZoom(&status, status.width() / 2, status.height() / 2, 0.0f, scale, scale);
    presentStatus(status);
}

void showStatusMessage(const char* message) {
    M5Canvas banner;
    banner.setColorDepth(16);
    if (!banner.createSprite(kDisplayWidth, 20)) return;
    banner.fillSprite(TFT_BLACK);
    banner.setTextColor(TFT_WHITE, TFT_BLACK);
    banner.drawString(message, 8, 6);
    presentStatus(banner);
}

bool begin() {
    pinMode(kPeripheralPower, OUTPUT);
    digitalWrite(kPeripheralPower, HIGH);

    for (int cs : {kLcdCs, kSdCs, kLoraCs}) {
        pinMode(cs, OUTPUT);
        digitalWrite(cs, HIGH);
    }
    pinMode(kLcdDc, OUTPUT);
    digitalWrite(kLcdDc, HIGH);
    pinMode(kSpiMiso, INPUT_PULLUP);
    pinMode(kLcdBacklight, OUTPUT);
    digitalWrite(kLcdBacklight, LOW);

    delay(500); // Allow the peripheral supply and keyboard to stabilize.
    Serial.printf("[T-Deck Plus] boot, PSRAM: %u bytes\n", ESP.getPsramSize());

    setBrightness(100);
    SPI.begin(kSpiSck, kSpiMiso, kSpiMosi);
    if (!SPI.bus()) return false;
    initPanel();
    showStatusMessage("T-Deck Plus: Starting Wi-Fi CSI");
    Serial.println("[T-Deck Plus] LCD commands sent over SPI at 40 MHz");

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

static lgfx::LGFX_Device& radarDisplay() {
    static LGFX_ExtILI9341 display;
    return display;
}

bool begin() {
    M5Cardputer.begin(M5.config(), true);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.fillScreen(TFT_BLACK);

    auto& display = radarDisplay();
    display.init();
    display.setRotation(7);
    display.fillScreen(TFT_BLACK);
    return true;
}

DisplaySize statusDisplaySize() {
    return {M5Cardputer.Display.width(), M5Cardputer.Display.height()};
}

void showStatusMessage(const char* message) {
    M5Cardputer.Display.drawString(message, 4, 4);
}

void presentStatus(M5Canvas& canvas) {
    canvas.pushSprite(&M5Cardputer.Display, 0, 0);
}

void presentRadar(M5Canvas& radar, M5Canvas&) {
    constexpr float scale = 320.0f / 240.0f;
    radar.pushRotateZoom(&radarDisplay(), 160, 120, 0.0f, scale, scale);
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
