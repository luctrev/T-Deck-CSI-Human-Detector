// SPDX-License-Identifier: MIT
#include <Arduino.h>
#include <SPI.h>
#include <array>
#include <initializer_list>

namespace {

constexpr int kPower = 10;
constexpr int kBacklight = 42;
constexpr int kTftCs = 12;
constexpr int kTftDc = 11;
constexpr int kSdCs = 39;
constexpr int kLoraCs = 9;
constexpr int kSck = 40;
constexpr int kMosi = 41;
constexpr int kMiso = 38;
constexpr int kWidth = 240;
constexpr int kHeight = 320;

void sendCommand(const SPISettings& settings, uint8_t command,
                 std::initializer_list<uint8_t> parameters = {}) {
    SPI.beginTransaction(settings);
    digitalWrite(kTftCs, LOW);
    digitalWrite(kTftDc, LOW);
    SPI.write(command);
    digitalWrite(kTftDc, HIGH);
    if (parameters.size() != 0) SPI.writeBytes(parameters.begin(), parameters.size());
    digitalWrite(kTftCs, HIGH);
    SPI.endTransaction();
}

void initPanel(const SPISettings& settings) {
    // ST7789 settings from LilyGoLib, TDeckDisplayConfig.h (LilyGO, MIT).
    sendCommand(settings, 0x01);
    delay(120);
    sendCommand(settings, 0x11);
    delay(120);
    sendCommand(settings, 0x13);
    sendCommand(settings, 0x36, {0x00});
    sendCommand(settings, 0x3A, {0x55});
    sendCommand(settings, 0xB2, {0x0C, 0x0C, 0x00, 0x33, 0x33});
    sendCommand(settings, 0xB7, {0x75});
    sendCommand(settings, 0xBB, {0x1A});
    sendCommand(settings, 0xC0, {0x2C});
    sendCommand(settings, 0xC2, {0x01});
    sendCommand(settings, 0xC3, {0x13});
    sendCommand(settings, 0xC4, {0x20});
    sendCommand(settings, 0xC6, {0x0F});
    sendCommand(settings, 0xE0, {0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38,
                                0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30});
    sendCommand(settings, 0xE1, {0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37,
                                0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x3E});
    sendCommand(settings, 0x21);
    sendCommand(settings, 0x2A, {0, 0, 0, uint8_t(kWidth - 1)});
    sendCommand(settings, 0x2B, {0, 0, uint8_t((kHeight - 1) >> 8), uint8_t(kHeight - 1)});
    delay(120);
    sendCommand(settings, 0x29);
    delay(120);
}

void fillPanel(const SPISettings& settings, uint16_t rgb565) {
    alignas(4) std::array<uint8_t, 2 * kWidth> row;
    for (int column = 0; column < kWidth; ++column) {
        row[column * 2] = rgb565 >> 8;
        row[column * 2 + 1] = rgb565 & 0xFF;
    }

    sendCommand(settings, 0x2A, {0, 0, 0, uint8_t(kWidth - 1)});
    sendCommand(settings, 0x2B, {0, 0, uint8_t((kHeight - 1) >> 8), uint8_t(kHeight - 1)});
    SPI.beginTransaction(settings);
    digitalWrite(kTftCs, LOW);
    digitalWrite(kTftDc, LOW);
    SPI.write(0x2C);
    digitalWrite(kTftDc, HIGH);
    for (int line = 0; line < kHeight; ++line) SPI.writeBytes(row.data(), row.size());
    digitalWrite(kTftCs, HIGH);
    SPI.endTransaction();
}

void testAtSpeed(unsigned mhz) {
    const SPISettings settings(mhz * 1000000, MSBFIRST, SPI_MODE0);
    Serial.printf("[LCD TEST] SPI %u MHz: initialization\n", mhz);
    initPanel(settings);

    const struct { const char* name; uint16_t value; } colors[] = {
        {"white", 0xFFFF}, {"red", 0xF800}, {"green", 0x07E0}, {"blue", 0x001F}
    };
    for (const auto& color : colors) {
        fillPanel(settings, color.value);
        Serial.printf("[LCD TEST] SPI %u MHz: %s sent\n", mhz, color.name);
        delay(1800);
    }
}

}

void setup() {
    Serial.begin(115200);

    pinMode(kPower, OUTPUT);
    digitalWrite(kPower, HIGH);
    for (int cs : {kTftCs, kSdCs, kLoraCs}) {
        pinMode(cs, OUTPUT);
        digitalWrite(cs, HIGH);
    }
    pinMode(kTftDc, OUTPUT);
    digitalWrite(kTftDc, HIGH);
    pinMode(kMiso, INPUT_PULLUP);
    pinMode(kBacklight, OUTPUT);
    digitalWrite(kBacklight, LOW);
    delay(1500);

    digitalWrite(kBacklight, HIGH);
    Serial.println("[LCD TEST] Backlight enabled on GPIO42");
    SPI.begin(kSck, kMiso, kMosi);
}

void loop() {
    testAtSpeed(10);
    testAtSpeed(40);
}
