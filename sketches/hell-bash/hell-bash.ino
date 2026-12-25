/*
 * RF-Clown v1 (modified) — Breadboard build
 * 2× nRF24L01+ PA+LNA, 3-pin RGB LED, WiFi jam mode
 * Shared SPI bus version (VSPI only)
 */

#include <SPI.h>
#include <RF24.h>
#include <ezButton.h>
#include "esp_bt.h"
#include "esp_wifi.h"

// --- Pins ---
constexpr int BUTTON_PIN = 33;
constexpr int LED_R = 25;
constexpr int LED_G = 26;
constexpr int LED_B = 27;
constexpr int SPI_SPEED = 8000000;

// --- Radios (Shared SPI bus) ---
SPIClass *sharedSPI = nullptr;
RF24 radioA(15, 5, SPI_SPEED);   // CE=15, CSN=5
RF24 radioB(22, 21, SPI_SPEED);  // CE=22, CSN=21

// --- UI ---
ezButton modeButton(BUTTON_PIN);

// --- Channel arrays ---
// nRF24 channel → WiFi channel mapping:
// WiFi 1  = 2412 MHz = nRF24 ch 12
// WiFi 2  = 2417 MHz = nRF24 ch 17
// WiFi 3  = 2422 MHz = nRF24 ch 22
// WiFi 4  = 2427 MHz = nRF24 ch 27
// WiFi 5  = 2432 MHz = nRF24 ch 32
// WiFi 6  = 2437 MHz = nRF24 ch 37
// WiFi 7  = 2442 MHz = nRF24 ch 42
// WiFi 8  = 2447 MHz = nRF24 ch 47
// WiFi 9  = 2452 MHz = nRF24 ch 52
// WiFi 10 = 2457 MHz = nRF24 ch 57
// WiFi 11 = 2462 MHz = nRF24 ch 62
// WiFi 12 = 2467 MHz = nRF24 ch 67
// WiFi 13 = 2472 MHz = nRF24 ch 72
// WiFi 14 = 2484 MHz = nRF24 ch 84
int wifi_channels[]      = {0, 12, 17, 22, 27, 32, 37, 42, 47, 52, 57, 62, 67, 72, 84};
int bluetooth_channels[] = {32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8, 22, 24, 26, 28, 30, 74, 76, 78, 80};
int ble_channels[]       = {2, 26, 80};

int currentMode = 0;  // 0=off, 1=BLE, 2=BT, 3=Combined, 4=WiFi

void configureRadio(RF24 &radio, int channel);
void handleModeChange();
void updateLED();

void setup() {
    Serial.begin(115200);
    esp_bt_controller_deinit();
    esp_wifi_disconnect();
    esp_wifi_stop();
    esp_wifi_deinit();

    pinMode(LED_R, OUTPUT);
    pinMode(LED_G, OUTPUT);
    pinMode(LED_B, OUTPUT);

    modeButton.setDebounceTime(100);
    updateLED();

    // --- Shared SPI bus initialization ---
    sharedSPI = new SPIClass(VSPI);
    sharedSPI->begin();

    bool a_ok = radioA.begin(sharedSPI);
    bool b_ok = radioB.begin(sharedSPI);

    Serial.print("Radio A init: "); Serial.println(a_ok ? "OK" : "FAIL");
    Serial.print("Radio B init: "); Serial.println(b_ok ? "OK" : "FAIL");

    if (a_ok) configureRadio(radioA, ble_channels[0]);
    if (b_ok) configureRadio(radioB, bluetooth_channels[0]);
}

void configureRadio(RF24 &radio, int channel) {
    radio.setAutoAck(false);
    radio.stopListening();
    radio.setRetries(0, 0);
    radio.setPALevel(RF24_PA_MAX, true);
    radio.setDataRate(RF24_2MBPS);
    radio.setCRCLength(RF24_CRC_DISABLED);
    radio.startConstCarrier(RF24_PA_MAX, channel);
}

void loop() {
    modeButton.loop();
    if (modeButton.isPressed()) {
        handleModeChange();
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
    currentMode = (currentMode + 1) % 5;
    Serial.print("Mode: ");
    Serial.println(currentMode);
    updateLED();

    if (currentMode > 0) {
        int ch;
        switch (currentMode) {
            case 2: ch = bluetooth_channels[0]; break;
            case 4: ch = wifi_channels[0];     break;
            default: ch = ble_channels[0];     break;
        }
        radioA.startConstCarrier(RF24_PA_MAX, ch);
        radioB.startConstCarrier(RF24_PA_MAX, ch);
    }
}

void updateLED() {
    // Common anode: 0 = on, 255 = off
    switch (currentMode) {
        case 0: analogWrite(LED_R,255); analogWrite(LED_G,255); analogWrite(LED_B,255); break;
        case 1: analogWrite(LED_R,255); analogWrite(LED_G,255); analogWrite(LED_B,0);   break; // Blue  = BLE
        case 2: analogWrite(LED_R,255); analogWrite(LED_G,0);   analogWrite(LED_B,255); break; // Green = BT
        case 3: analogWrite(LED_R,0);   analogWrite(LED_G,255); analogWrite(LED_B,255); break; // Red   = Combined
        case 4: analogWrite(LED_R,0);   analogWrite(LED_G,0);   analogWrite(LED_B,0);   break; // White = WiFi
    }
}