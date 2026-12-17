#include <cassert>
#include <iostream>
#include "UI.h"
#include "SettingsStore.h"
#include <Preferences.h>
int main(){
    UI ui;
    SettingsStore store;
    GraphSettings loaded;
    assert(!store.load(loaded)); // Empty NVS -> defaults.
    ui.loadSettings(loaded);
    assert(loaded.style(0).smoothWindow==1 && loaded.style(1).smoothWindow==1 &&
           loaded.style(2).smoothWindow==5);
    // Altes NVS-Layout exakt nachbilden. Mapping und Farbe migrieren;
    // der fruehere Byte-Reserviert-Wert wird NICHT als Smooth interpretiert.
    struct OldGraph{float min,max;uint16_t color;uint8_t visible,reserved;};
    struct OldSettings{uint32_t magic;OldGraph graph[3];};
    static_assert(sizeof(OldSettings)==40,"NVS v1");
    OldSettings old{0x53444701,{{-10,40,0xF800,1,0},{10,90,0x001F,0,0},{900,1050,0xFFE0,1,0}}};
    Preferences p;
    assert(p.begin("sensordash",false));
    assert(p.putBytes("graphs-v1",&old,sizeof old)==sizeof old);
    uint8_t legacyRate=5;
    p.putBytes("rate-v1",&legacyRate,sizeof legacyRate);p.end();
    GraphSettings migrated;
    assert(store.load(migrated));
    assert(migrated.style(0).range.min==-10 && !migrated.visible(1) &&
           migrated.style(2).color==0xFFE0 && migrated.style(2).range.max==1050 &&
           migrated.style(2).smoothWindow==5);
    LogInfo info{SdState::Ready,HistoryState::Idle,0,0,0,0,4,EjectState::None};
    lgfx::LovyanGFX canvas;
    const Measurements sample{{25.1f,45.2f,967.3f}};
    uint32_t now=0,localStamp=0;
    CivilClock::encode({2024,2,29,12,34,56},localStamp);
    ui.render(canvas,sample,info,true,localStamp);
    assert(canvas.stringColors[0]==0xF800 && canvas.stringColors[1]==0x001F &&
           canvas.stringColors[2]==0x07E0); // Exact RGB565, including pure blue.
    canvas.stringColors.clear();
    auto tap=[&](int x,int y){
        auto a=ui.onTouch(TouchPoint{int16_t(x),int16_t(y)},now+=100,info,localStamp);
        canvas.stringColors.clear();
        ui.render(canvas,sample,info,true,localStamp);
        return a.type;
    };
    assert(tap(80,290)==UiActionType::None && ui.isGraphPage()); // Reveal only.
    tap(80,290);
    assert(!ui.isGraphPage());
    tap(316,100); // View -> temperature colour.
    tap(400,90); // Yellow.
    assert(tap(350,290)==UiActionType::SaveSettings);
    assert(ui.settings().style(0).color==0xFFE0);
    assert(canvas.stringColors[0]==0xFFE0 && canvas.stringColors[1]==0x001F);
    assert(tap(243,160)==UiActionType::SaveSettings);
    assert(!ui.channelVisible(1) && ui.channelVisible(0));
    tap(405,100); // View -> Map for temperature.
    assert(!ui.isGraphPage());
    auto enterTwoDigits=[&](int fieldX,int firstX,int firstY){
        tap(fieldX,150);
        tap(406,166); // CLR.
        tap(firstX,firstY);
        tap(70,244);  // 0.
        tap(406,244); // OK.
    };
    enterTwoDigits(110,182,166); // Min 50 > max 31.9 -> reject.
    assert(tap(350,291)==UiActionType::None);
    assert(ui.settings().style(0).range.min==0);
    enterTwoDigits(110,70,205); // Minimum = 10.
    enterTwoDigits(355,70,166); // Maximum = 40.
    assert(tap(350,291)==UiActionType::SaveSettings); // Returns to View.
    assert(ui.settings().style(0).range.min==10 &&
           ui.settings().style(0).range.max==40);
    assert(ui.settings().style(1).range.min==cfg::Ranges[1].min);
    ui.onSettingsSaved(false);
    tap(405,100); // Reopen for retry.
    assert(tap(350,291)==UiActionType::SaveSettings);
    assert(store.save(ui.settings()));
    ui.onSettingsSaved(true);
    assert(store.load(loaded));
    assert(loaded.style(0).color==0xFFE0 && loaded.style(0).range.max==40 &&
           loaded.style(0).range.min==10 && !loaded.visible(1));
    tap(405,160); // Map humidity, not temperature.
    enterTwoDigits(110,182,166); // humidity min 50.
    assert(tap(350,291)==UiActionType::SaveSettings);
    assert(ui.settings().style(1).range.min==50 && ui.settings().style(0).range.min==10);
    tap(405,220); // Pressure.
    enterTwoDigits(110,70,205);
    tap(100,290); // Cancel pressure change.
    assert(ui.settings().style(2).range.min==930);
    tap(240,290); // View -> graph
    assert(ui.isGraphPage());
    tap(390,290); // Settings
    tap(100,145); // Time (left).
    // 31 February is rejected.
    tap(80,125);tap(294,205);tap(70,205);tap(406,244); // 31
    assert(tap(355,290)==UiActionType::None);
    // Set day 29.
    tap(80,125);tap(182,205);tap(294,127);tap(406,244);
    // Set hour 23; reject 24 first (stay keypad).
    tap(80,205);tap(182,205);tap(70,166);tap(406,244);
    tap(406,166);tap(182,205);tap(294,205);tap(406,244);
    auto timeAction=ui.onTouch(TouchPoint{350,290},now+=100,info,localStamp);
    assert(timeAction.type==UiActionType::SetTime);
    CivilDateTime c{};
    assert(CivilClock::decode(timeAction.seconds,c) && c.day==29 && c.month==2 &&
           c.year==2024 && c.hour==23 && c.minute==34 && c.second==56);
    localStamp=timeAction.seconds;ui.onTimeSaved(true);
    tap(100,290); // Time -> Settings
    tap(355,145); // Smooth (right).
    tap(295,100); // Temp: 3
    tap(419,160); // Humidity: 10
    tap(295,220); // Pressure: 3
    assert(ui.settings().style(0).smoothWindow==1 && ui.settings().style(2).smoothWindow==5);
    assert(tap(350,290)==UiActionType::SaveSettings);
    assert(ui.settings().style(0).smoothWindow==3 &&
           ui.settings().style(1).smoothWindow==10 && ui.settings().style(2).smoothWindow==3);
    assert(store.save(ui.settings()));ui.onSettingsSaved(true);
    assert(store.load(loaded) && loaded.style(0).color==0xFFE0 &&
           loaded.style(0).smoothWindow==3 && loaded.style(1).smoothWindow==10 &&
           loaded.style(2).smoothWindow==3);
    tap(230,220); // Pressure off, discard draft.
    tap(100,290);
    assert(ui.settings().style(2).smoothWindow==3);
    tap(240,290); // Settings -> graph
    assert(ui.isGraphPage() && !ui.isHistory());
    tap(240,290); // Log.
    auto action=ui.onTouch(TouchPoint{100,180},now+=100,info,localStamp);
    assert(action.type==UiActionType::History && action.period==4 && action.seconds==604800);
    ui.openHistory(action.period,now);
    assert(ui.isHistory());
    tap(240,290); // Log from history.
    tap(390,290); // Live.
    assert(ui.isGraphPage() && !ui.isHistory());
    // Mount failure blocks history/flush but does not stop live UI.
    tap(240,290);
    info.sd=SdState::MountError;
    assert(tap(100,180)==UiActionType::None);
    assert(tap(355,180)==UiActionType::None);
    assert(tap(240,219)==UiActionType::None);
    info.sd=SdState::Ready;
    assert(tap(240,219)==UiActionType::Eject);
    info.eject=EjectState::Requested;
    assert(tap(240,219)==UiActionType::None);
    assert(tap(100,180)==UiActionType::None && tap(355,180)==UiActionType::None);
    info.eject=EjectState::Failed;
    assert(tap(240,219)==UiActionType::Eject);
    assert(tap(355,180)==UiActionType::None);
    info.eject=EjectState::Safe;
    info.sd=SdState::Unavailable;
    assert(tap(240,219)==UiActionType::None && tap(100,180)==UiActionType::None);
    tap(240,290);
    assert(ui.isGraphPage());
    assert(ui.update(now+cfg::OverlayMs));
    std::cout<<"Touch-Pfade View/exakte Farbe/Map je Kanal/Time/Smooth/Log/Eject, NVS-RAM-Mock OK.\n";
}
