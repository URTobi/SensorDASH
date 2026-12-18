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
    ui.render(canvas,sample,info,nullptr,localStamp);
    assert(canvas.stringColors[0]==0xF800 && canvas.stringColors[1]==0x001F &&
           canvas.stringColors[2]==0x07E0); // Exact RGB565, including pure blue.
    canvas.stringColors.clear();
    auto tap=[&](int x,int y){
        auto a=ui.onTouch(TouchPoint{int16_t(x),int16_t(y)},now+=100,info,localStamp);
        canvas.stringColors.clear();
        ui.render(canvas,sample,info,nullptr,localStamp);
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
    // Actual touch-event routing: hold only in Ready history, drag, release.
    UI cursorUI;
    GraphSettings styles;
    assert(styles.setColor(0,0xFFE0));
    assert(styles.setSmooth(2,10));
    styles.toggle(1); // cursor always shows all three measurements.
    cursorUI.loadSettings(styles);
    HistoryBuffer history;
    history.reset(480000,480);
    const Measurements historical{{12.3f,56.7f,999.1f}}, other{{13.4f,57.8f,998.2f}};
    history.add(makeRecord(1000,historical,localStamp,0));
    history.add(makeRecord(480000,other,0,0));
    info={SdState::Ready,HistoryState::Ready,0,0,0,100,4,EjectState::None};
    uint32_t clock=10000;
    cursorUI.openHistory(0,clock);
    auto event=[&](TouchPhase phase,int x,int y,uint32_t delta){
        clock+=delta;
        return cursorUI.onTouchEvent({phase,{x,y}},clock,info,localStamp);
    };
    assert(cursorUI.update(clock+cfg::OverlayMs));clock+=cfg::OverlayMs;
    assert(!event(TouchPhase::Down,0,100,0).redraw);
    assert(cursorUI.cursorX()==-1);
    assert(!event(TouchPhase::Held,0,100,cfg::CursorHoldMs-1).redraw);
    assert(event(TouchPhase::Held,0,100,1).redraw && cursorUI.cursorX()==0);
    canvas.strings.clear();
    cursorUI.render(canvas,sample,info,&history,localStamp);
    assert(canvas.strings.size()==7);
    assert(canvas.strings[0].value=="T 25.1  C" && canvas.strings[0].y==5);
    assert(canvas.strings[3].value=="T 12.3  C" && canvas.strings[3].y==28 &&
           canvas.strings[3].color==0xFFE0);
    assert(canvas.strings[4].value=="rH 56.7 %" && canvas.strings[4].color==0x001F);
    assert(canvas.strings[5].value=="P 999.1 hPa" && canvas.strings[5].color==0x07E0);
    assert(canvas.strings[6].value.find("29.02.2024")!=std::string::npos);
    assert(!event(TouchPhase::Held,0,150,20).redraw);
    assert(event(TouchPhase::Held,479,100,20).redraw && cursorUI.cursorX()==479);
    canvas.strings.clear();cursorUI.render(canvas,sample,info,&history,localStamp);
    assert(canvas.strings[3].value=="T 13.4  C");
    assert(canvas.strings[6].value.find("Betriebszeit")!=std::string::npos);
    assert(event(TouchPhase::Held,120,100,20).redraw);
    canvas.strings.clear();cursorUI.render(canvas,sample,info,&history,localStamp);
    assert(canvas.strings[3].value=="T --  C" && canvas.strings[4].value=="rH -- %" &&
           canvas.strings[5].value=="P -- hPa");
    assert(canvas.strings[6].value.find("Keine Messwerte")!=std::string::npos);
    assert(event(TouchPhase::Up,120,100,20).redraw && cursorUI.cursorX()==-1);
    canvas.strings.clear();cursorUI.render(canvas,sample,info,&history,localStamp);
    assert(canvas.strings.size()==4); // no overlay or second line
    // A short tap reveals the old overlay, not the cursor.
    assert(!event(TouchPhase::Down,80,170,20).redraw);
    assert(event(TouchPhase::Up,80,170,100).redraw && cursorUI.cursorX()==-1);
    assert(event(TouchPhase::Down,240,290,20).redraw && !cursorUI.isHistory()); // Log
    assert(!event(TouchPhase::Held,240,290,500).redraw); // no repeated action
    assert(!event(TouchPhase::Up,240,290,20).redraw);
    assert(event(TouchPhase::Down,390,290,20).redraw && cursorUI.isGraphPage() && !cursorUI.isHistory());
    assert(!event(TouchPhase::Held,100,100,500).redraw && cursorUI.cursorX()==-1);
    // New snapshots and cancelled touch clear the cursor; loading does not arm it.
    cursorUI.openHistory(0,clock);
    event(TouchPhase::Down,100,100,20);
    assert(event(TouchPhase::Held,100,100,cfg::CursorHoldMs).redraw);
    assert(event(TouchPhase::Cancel,100,100,20).redraw && cursorUI.cursorX()==-1);
    info.history=HistoryState::Loading;
    event(TouchPhase::Down,120,100,20);
    assert(!event(TouchPhase::Held,120,100,500).redraw && cursorUI.cursorX()==-1);
    info.history=HistoryState::Ready;
    cursorUI.openHistory(1,clock);
    assert(cursorUI.cursorX()==-1);
    std::cout<<"Touch-Pfade View/Map/Time/Smooth/Log/Eject, Cursor-Hold/Drag/Up, farbige Rohwerte und NVS OK.\n";
}
