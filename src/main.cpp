#include <Arduino.h>
#include <Wire.h>
#include "AppConfig.h"
#include "BmeSensor.h"
#include "Display.h"
#include "GraphBuffer.h"
#include "TouchInput.h"
#include "UI.h"
#include "SdLogger.h"
#include "SettingsStore.h"
#include "CivilClock.h"
#include "SampleScheduler.h"

namespace {
Display lcd;
BmeSensor sensor;
GraphBuffer graph;
TouchInput touch;
UI ui;
SdLogger logger;
SettingsStore settingsStore;
CivilClock calendar;
SampleScheduler scheduler;
Measurements latest=Measurements::missing();
uint64_t logBaseMs=1000,lastLogMs=1000;
bool ready=false;
EjectState displayedEject=EjectState::None;

void redraw() {
    // Atomare Momentaufnahme; History-Puffer darf nur bei Ready gelesen werden.
    const LogInfo info=logger.info();
    displayedEject=info.eject;
    const HistoryBuffer* history=info.history==HistoryState::Ready ? &logger.history():nullptr;
    lcd.render(graph,latest,ui,info,history,calendar.stamp());
}
void takeSample() {
    latest=sensor.read();
    graph.push(latest);
    const uint32_t captured=millis();
    calendar.update(captured);
    lastLogMs=logBaseMs+scheduler.elapsedAt(captured);
    logger.enqueue(lastLogMs,latest,calendar.stamp(),calendar.millisecond());
}
}

void setup() {
    Serial.begin(115200);
    delay(250); // Kurze Einschwingzeit fuer SD-Karte nach Kaltstart.
    // SD vor LCD/Sprite, I2C und Sensor initialisieren: mehr freier interner RAM.
    // Fehlende Karte verhindert den Livebetrieb NICHT.
    logger.begin();
    if (!lcd.beginScreen()) return;
    GraphSettings saved;
    if(settingsStore.load(saved)) Serial.println("Graph-Einstellungen geladen.");
    else Serial.println("Standard-Mapping und -Farben aktiv.");
    ui.loadSettings(saved);
    graph.clear();
    redraw();
    Wire.begin(cfg::I2cSda,cfg::I2cScl,cfg::I2cHz);
    touch.begin();
    sensor.begin();
    logBaseMs=logger.firstTickMs();
    scheduler.start(millis());
    takeSample();
    redraw();
    ready=true;
}

void loop() {
    if(!ready) {delay(100);return;}
    uint32_t now=millis();
    calendar.update(now);
    bool dirty=false;

    // Messraster priorisieren. Graph, Zahlen, Logger erhalten denselben Datensatz.
    const uint32_t elapsed=scheduler.advance(now);
    if(elapsed) {
        if(elapsed>1) graph.skip(elapsed-1);
        takeSample();
        dirty=true;
    }

    now=millis();
    TouchEvent event{};
    if(touch.poll(now,event)) {
        calendar.update(now);
        const auto input=ui.onTouchEvent(event,now,logger.info(),calendar.stamp());
        const auto action=input.action;
        if(action.type==UiActionType::SaveSettings)
            ui.onSettingsSaved(settingsStore.save(ui.settings()));
        if(action.type==UiActionType::SetTime) ui.onTimeSaved(calendar.set(action.seconds,millis()));
        if(action.type==UiActionType::Flush) logger.requestFlush();
        if(action.type==UiActionType::Eject) logger.requestEject();
        if(action.type==UiActionType::History && logger.requestHistory(lastLogMs,action.seconds))
            ui.openHistory(action.period,now);
        dirty|=input.redraw;
    }
    if(ui.update(now)) dirty=true;
    if(logger.info().eject!=displayedEject)dirty=true;
    if(dirty) redraw();
    delay(1);
}
