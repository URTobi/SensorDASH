#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "Measurements.h"
#include "OverlayState.h"
#include "TouchGeometry.h"
#include "GraphSettings.h"
#include "NumberEntry.h"
#include "LogInfo.h"
#include "CivilClock.h"
#include "HistoryBuffer.h"
#include "HistoryCursor.h"

enum class UiActionType { None, Flush, Eject, History, SaveSettings, SetTime };
struct UiAction { UiActionType type; uint32_t seconds; int period; }; // seconds: Zeitraum oder lokaler Zeitstempel

struct UiInputResult { UiAction action; bool redraw; };

class UI {
public:
    UiInputResult onTouchEvent(const TouchEvent& event,uint32_t now,const LogInfo& info,uint32_t localStamp);
    int cursorX() const {return isHistory()?cursor_.x():-1;}
    UiAction onTouch(TouchPoint point,uint32_t now,const LogInfo& info,uint32_t localStamp);
    bool update(uint32_t now) {return isGraphPage() && overlay_.update(now);}
    void openHistory(int period,uint32_t now);
    bool isGraphPage() const {return page_==Page::Live || page_==Page::History;}
    bool isHistory() const {return page_==Page::History;}
    bool channelVisible(int c) const {return settings_.visible(c);}
    const GraphSettings& settings() const {return settings_;}
    void loadSettings(const GraphSettings& settings) {settings_=settings;}
    void onSettingsSaved(bool ok);
    void onTimeSaved(bool ok);
    void render(lgfx::LovyanGFX& canvas,const Measurements& sample,const LogInfo& info,
                const HistoryBuffer* history,uint32_t localStamp) const;
private:
    enum class Page { Live, History, View, Color, Settings, Mapping, Time, Smooth, Keypad, TimeKeypad, Log };
    Page page_=Page::Live,origin_=Page::Live;
    OverlayState overlay_;
    HistoryCursor cursor_;
    GraphSettings settings_;
    cfg::Range draftRange_{};
    uint8_t draftSmooth_[cfg::Channels]{};
    int period_=0, channel_=0;
    uint16_t draftColor_=0;
    bool editingMin_=true,storageDirty_=false;
    int timeDraft_[6]{},timeField_=0;
    NumberEntry entry_;
    char notice_[80]{};

    void backToGraph(uint32_t now) {page_=origin_;overlay_.onTouch(now);clearNotice();}
    void openSettings();
    void openMapping(int channel);
    void openSmooth();
    void openTime(uint32_t localStamp);
    void openTimeKeypad(int field);
    void openColor(int channel);
    void openKeypad(bool editMin);
    void clearNotice(){notice_[0]=0;}
    void setNotice(const char* message);
};
