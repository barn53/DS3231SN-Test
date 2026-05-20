#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <RTClib.h>
#include <Wire.h>

// Neopixel constants
constexpr uint8_t LED_PIN = 7; //  D7 / GPIO7 on the LOLIN C3 Mini.
constexpr uint8_t LED_COUNT = 114;
constexpr uint8_t BRIGHTNESS = 45;
constexpr uint8_t MAX_LIT_PIXELS = 12;
constexpr uint8_t MIN_SPARKLE_LEVEL = 35;

Adafruit_NeoPixel pixel(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// RTC constants
constexpr uint8_t RTC_SDA = 8;
constexpr uint8_t RTC_SCL = 10;
RTC_DS3231 rtc;

// Display constants
#include <SPI.h>
#include <TFT_eSPI.h>

constexpr int16_t TIME_TEXT_X = 120;
constexpr int16_t TIME_TEXT_Y = 120;
constexpr int16_t TIME_AREA_X = 0;
constexpr int16_t TIME_AREA_Y = 100;
constexpr int16_t TIME_AREA_WIDTH = 240;
constexpr int16_t TIME_AREA_HEIGHT = 40;
constexpr uint16_t TIME_TEXT_COLOR = TFT_WHITE;
constexpr uint16_t TIME_BACKGROUND_COLOR = TFT_BLACK;

TFT_eSPI tft = TFT_eSPI();

uint32_t colorWheel(uint8_t position)
{
    position = 255 - position;

    if (position < 85) {
        return pixel.Color(255 - position * 3, 0, position * 3);
    }

    if (position < 170) {
        position -= 85;
        return pixel.Color(0, position * 3, 255 - position * 3);
    }

    position -= 170;
    return pixel.Color(position * 3, 255 - position * 3, 0);
}

void drawClock(bool force = false)
{
    static uint32_t lastPoll = 0;
    static uint8_t lastSecond = 255;

    const uint32_t nowMillis = millis();
    if (!force && nowMillis - lastPoll < 100) {
        return;
    }
    lastPoll = nowMillis;

    const DateTime now = rtc.now();
    if (!force && now.second() == lastSecond) {
        return;
    }
    lastSecond = now.second();

    char timeText[9];
    snprintf(timeText, sizeof(timeText), "%02u:%02u:%02u", now.hour(), now.minute(), now.second());

    tft.fillRect(TIME_AREA_X, TIME_AREA_Y, TIME_AREA_WIDTH, TIME_AREA_HEIGHT, TIME_BACKGROUND_COLOR);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(7);
    tft.setTextColor(TIME_TEXT_COLOR, TIME_BACKGROUND_COLOR);
    tft.drawString(timeText, TIME_TEXT_X, TIME_TEXT_Y);
}

void setup()
{
    Wire.begin(RTC_SDA, RTC_SCL);
    rtc.begin();

    if (rtc.lostPower()) {
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    tft.init();
    tft.setRotation(2);
    tft.fillScreen(TFT_BLACK);
    drawClock(true);

    randomSeed(esp_random());
    pixel.begin();
    pixel.setBrightness(BRIGHTNESS);
    pixel.clear();
    pixel.show();
}

void loop()
{
    static uint32_t lastFrame = 0;
    static uint8_t hue = 0;
    static uint8_t phase = 0;

    drawClock();

    const uint32_t nowMillis = millis();
    if (nowMillis - lastFrame < 70) {
        return;
    }
    lastFrame = nowMillis;

    const uint8_t baseHue = hue++;

    pixel.clear();

    if (phase < 128) {
        const uint8_t pulse = phase < 64 ? phase * 4 : (127 - phase) * 4;
        pixel.setBrightness(map(pulse, 0, 252, 15, BRIGHTNESS));
        phase++;
    } else {
        pixel.setBrightness(BRIGHTNESS);
        phase = 0;
    }

    for (uint8_t lit = 0; lit < MAX_LIT_PIXELS; lit++) {
        const uint8_t pixelIndex = random(LED_COUNT);
        const uint8_t intensity = random(MIN_SPARKLE_LEVEL, 256);
        const uint32_t color = colorWheel(baseHue + random(64));

        pixel.setPixelColor(pixelIndex,
            pixel.Color(
                (uint8_t)(((color >> 16) & 0xFF) * intensity / 255),
                (uint8_t)(((color >> 8) & 0xFF) * intensity / 255),
                (uint8_t)((color & 0xFF) * intensity / 255)));
    }

    pixel.show();
}
