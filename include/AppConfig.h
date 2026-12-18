#pragma once
#include <stdint.h>

namespace cfg {
// ES3C40P (ST7796S), unveraenderte funktionierende Display-Konfiguration.
constexpr int PanelWidth = 320;
constexpr int PanelHeight = 480;
constexpr int Rotation = 1;
constexpr int Width = 480;
constexpr int Height = 320;
constexpr int BacklightPin = 45;
constexpr int LcdCs = 10, LcdDc = 46, LcdSck = 12, LcdMosi = 11, LcdMiso = 13;
constexpr uint32_t SpiHz = 40000000;

// BME280 und FT6336U teilen sich denselben I2C-Bus.
constexpr int I2cSda = 16, I2cScl = 15;
constexpr uint32_t I2cHz = 100000;
constexpr int TouchReset = 18, TouchIrq = 17;
constexpr uint8_t TouchAddress = 0x38;
constexpr uint32_t TouchPollMs = 20;
constexpr uint32_t CursorHoldMs = 350; // kurzer Tap bleibt Menue, Halten aktiviert den Cursor.
constexpr uint32_t TouchReleaseTimeoutMs = 300; // bei I2C-Ausfall Cursor nicht festhalten
// FT6336U-Rohdaten: Portrait 320x480, danach Rotation 1.
// Bei anderer Touch-Einbaulage die folgenden Schalter anpassen.
constexpr bool TouchRawSwapXY = false;
constexpr bool TouchFlipX = false;  // Landschafts-X spiegeln
constexpr bool TouchFlipY = false;  // Landschafts-Y spiegeln

// Interner SDMMC-Slot des ES3C40P (4 Bit).
constexpr int SdClk = 38, SdCmd = 40, SdD0 = 39, SdD1 = 41, SdD2 = 48, SdD3 = 47;
constexpr uint32_t LogBatchRecords = 120; // ca. 2 Minuten bei festen 1 Hz.
constexpr uint32_t LogFlushIntervalMs = 120000;
constexpr uint32_t LogQueueRecords = 128;
constexpr uint32_t LogFallbackBatchRecords = 60, LogFallbackQueueRecords = 64;
constexpr uint32_t LogRetryMs = 30000;
constexpr uint32_t LogReadChunk = 128; // weniger statischer interner RAM
constexpr uint32_t OverlayMs = 5000;
constexpr uint32_t SampleIntervalMs = 1000;
constexpr uint32_t SensorRetryMs = 5000;

constexpr int Channels = 3;
enum Channel { Temperature, Humidity, Pressure };
constexpr uint16_t Colors[Channels] = {0xF800, 0x001F, 0x07E0};
constexpr uint8_t SmoothDefaults[Channels] = {1,1,5}; // 1 = aus, Druck leicht glaetten.
constexpr int16_t Missing = -1;
struct Range { float min, max; };
constexpr Range Ranges[Channels] = {
    {0.0f, 31.9f},
    {10.0f, 90.0f},
    {930.0f, 1000.0f}
};
}
