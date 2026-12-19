/*
 * RF-Clown v1 (modified) — Breadboard build with OLED
 * 2× nRF24L01+ PA+LNA, u8g2 OLED (128x64 I2C), 3-pin RGB LED
 * 5 modes: Off, BLE, BT, Combined, WiFi
 */

#include <SPI.h>
#include <Wire.h>
#include <RF24.h>
#include <ezButton.h>
#include <U8g2lib.h>
#include "esp_bt.h"
#include "esp_wifi.h"

// --- Pins ---
constexpr int BUTTON_PIN = 33;
constexpr int LED_R = 25;
constexpr int LED_G = 26;
constexpr int LED_B = 27;
constexpr int SPI_SPEED = 8000000;

// --- OLED (128x64 I2C) ---
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// --- Radios ---
SPIClass *spiVSPI = nullptr;
SPIClass *spiHSPI = nullptr;
RF24 radioA(15, 5, SPI_SPEED);
RF24 radioB(22, 21, SPI_SPEED);

// --- UI ---
ezButton modeButton(BUTTON_PIN);

// --- Channel arrays ---
int wifi_channels[]      = {0, 12, 17, 22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 72, 84};
int bluetooth_channels[] = {32,34,46,48,50,52,0,1,2,4,6,8,22,24,26,28,30,74,76,78,80};
int ble_channels[]       = {2, 26, 80};

int currentMode = 0;  // 0=off, 1=BLE, 2=BT, 3=Combined, 4=WiFi

// --- Mode labels ---
static const char* modeNames[] = {"OFF", "BLE", "BT", "COMBINED", "WIFI"};
static const int modeCount = 5;

void configureRadio(RF24 &radio, int channel);
void handleModeChange();
void updateLED();
void drawScreen();

void setup() {
    Serial.begin(115200);
    esp_bt_controller_deinit();
    esp_wifi_disconnect();
    esp_wifi_stop();
    esp_wifi_deinit();

    pinMode(LED_R, OUTPUT);
    pinMode(LED_G, OUTPUT);
    pinMode(LED_B, OUTPUT);

    // OLED
    Wire.begin(21, 22);  // SDA=21, SCL=22
    Wire.setClock(400000);
    u8g2.begin();
    u8g2.setBusClock(400000);
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.setFontPosTop();

    modeButton.setDebounceTime(100);
    updateLED();
    drawScreen();

    spiVSPI = new SPIClass(VSPI);
    spiVSPI->begin();
    configureRadio(radioA, ble_channels[0]);

    spiHSPI = new SPIClass(HSPI);
    spiHSPI->begin();
    configureRadio(radioB, bluetooth_channels[0]);
}

void configureRadio(RF24 &radio, int channel) {
    if (radio.begin()) {
        radio.setAutoAck(false);
        radio.stopListening();
        radio.setRetries(0, 0);
        radio.setPALevel(RF24_PA_MAX, true);
        radio.setDataRate(RF24_2MBPS);
        radio.setCRCLength(RF24_CRC_DISABLED);
        radio.startConstCarrier(RF24_PA_MAX, channel);
    }
}

void loop() {
    modeButton.loop();
    if (modeButton.isPressed()) {
        handleModeChange();
        drawScreen();
    }

    if (currentMode == 0) {
        radioA.stopConstCarrier();
        radioB.stopConstCarrier();
        return;
    }

    switch (currentMode) {
        case 1: {
            int ch = ble_channels[random(0, 3)];
            radioA.setChannel(ch);
            radioB.setChannel(ch);
            break;
        }
        case 2: {
            int ch = bluetooth_channels[random(0, sizeof(bluetooth_channels)/sizeof(int))];
            radioA.setChannel(ch);
            radioB.setChannel(ch);
            break;
        }
        case 3: {
            if (random(0, 2)) {
                int ch = bluetooth_channels[random(0, sizeof(bluetooth_channels)/sizeof(int))];
                radioA.setChannel(ch);
                radioB.setChannel(ch);
            } else {
                int ch = ble_channels[random(0, 3)];
                radioA.setChannel(ch);
                radioB.setChannel(ch);
            }
            break;
        }
        case 4: {
            int ch = wifi_channels[random(0, sizeof(wifi_channels)/sizeof(int))];
            radioA.setChannel(ch);
            radioB.setChannel(ch);
            break;
        }
    }
}

void handleModeChange() {
    currentMode = (currentMode + 1) % modeCount;
    Serial.print("Mode: ");
    Serial.println(currentMode);
    updateLED();

    if (currentMode > 0) {
        int ch;
        switch (currentMode) {
            case 2: ch = bluetooth_channels[0]; break;
            case 4: ch = wifi_channels[0];      break;
            default: ch = ble_channels[0];      break;
        }
        radioA.startConstCarrier(RF24_PA_MAX, ch);
        radioB.startConstCarrier(RF24_PA_MAX, ch);
    }
}

void updateLED() {
    // Common anode: 0 = on, 255 = off
    switch (currentMode) {
        case 0: analogWrite(LED_R,255); analogWrite(LED_G,255); analogWrite(LED_B,255); break;
        case 1: analogWrite(LED_R,255); analogWrite(LED_G,255); analogWrite(LED_B,0);   break;
        case 2: analogWrite(LED_R,255); analogWrite(LED_G,0);   analogWrite(LED_B,255); break;
        case 3: analogWrite(LED_R,0);   analogWrite(LED_G,255); analogWrite(LED_B,255); break;
        case 4: analogWrite(LED_R,0);   analogWrite(LED_G,0);   analogWrite(LED_B,0);   break;
    }
}

void drawScreen() {
    u8g2.clearBuffer();

    // Header bar
    u8g2.setDrawColor(1);
    u8g2.drawBox(0, 0, 128, 14);
    u8g2.setDrawColor(0);
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.drawStr(4, 3, "RF-Clown v1");
    int vw = u8g2.getStrWidth("v1");
    u8g2.drawStr(124 - vw, 3, "v1");
    u8g2.setDrawColor(1);
    u8g2.drawHLine(0, 13, 128);

    // Mode name (large)
    u8g2.setFont(u8g2_font_7x13B_tr);
    u8g2.drawStr(4, 24, modeNames[currentMode]);

    // Status
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.drawStr(4, 48, currentMode == 0 ? "DEACTIVE" : "ACTIVE");

    // Mode dots (pagination)
    int totalW = modeCount * 8 - 4;
    int startX = (128 - totalW) / 2;
    for (int i = 0; i < modeCount; i++) {
        int x = startX + i * 8;
        if (i == currentMode) u8g2.drawDisc(x, 62, 2);
        else                  u8g2.drawCircle(x, 62, 2);
    }

    u8g2.sendBuffer();
}   