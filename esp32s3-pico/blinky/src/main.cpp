#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

// Waveshare ESP32-S3-Pico has a single WS2812B on GPIO 21
#define RGB_PIN 21
Adafruit_NeoPixel pixels(1, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  pixels.begin();
  pixels.setBrightness(20);
}

void loop() {
  pixels.setPixelColor(0, Adafruit_NeoPixel::Color(255, 0, 0));
  pixels.show();
  delay(500);

  pixels.setPixelColor(0, Adafruit_NeoPixel::Color(0, 0, 0));
  pixels.show();
  delay(500);
}
