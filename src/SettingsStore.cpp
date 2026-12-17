#include <Arduino.h>
#include <Preferences.h>
#include "SettingsStore.h"

namespace {
constexpr uint32_t Magic1=0x53444701,Magic2=0x53444702;
struct SavedGraph {
    float min,max;
    uint16_t color;
    uint8_t visible,smooth;
};
struct SavedSettings {
    uint32_t version;
    SavedGraph graph[cfg::Channels];
};
static_assert(sizeof(SavedSettings)==40,"NVS-Format");
constexpr char Name[]="sensordash";
constexpr char Key1[]="graphs-v1",Key2[]="graphs-v2";

bool readSettings(Preferences& p,const char* key,uint32_t version,GraphSettings& result){
    SavedSettings saved{};
    if(p.getBytesLength(key)!=sizeof saved ||
       p.getBytes(key,&saved,sizeof saved)!=sizeof saved || saved.version!=version)
        return false;
    GraphSettings candidate;
    for(int c=0;c<cfg::Channels;++c){
        const auto& g=saved.graph[c];
        if(g.visible>1 || !candidate.setColor(c,g.color) ||
           !candidate.setRange(c,{g.min,g.max}))return false;
        candidate.setVisible(c,g.visible!=0);
        // Version 1 hatte kein Smooth-Feld: Standardwerte uebernehmen,
        // alle vorhandenen Farben, Bereiche und Sichtbarkeiten erhalten.
        if(version==Magic2 && !candidate.setSmooth(c,g.smooth))return false;
    }
    result=candidate;
    return true;
}
}

bool SettingsStore::load(GraphSettings& settings){
    settings=GraphSettings{};
    Preferences p;
    if(!p.begin(Name,true))return false;
    const bool ok=readSettings(p,Key2,Magic2,settings) || readSettings(p,Key1,Magic1,settings);
    p.end();return ok;
}
bool SettingsStore::save(const GraphSettings& settings){
    SavedSettings saved{};
    saved.version=Magic2;
    for(int c=0;c<cfg::Channels;++c){
        const auto& g=settings.style(c);
        if(!GraphSettings::validRange(g.range) || !g.color ||
           !GraphSmoother::validWindow(g.smoothWindow))return false;
        saved.graph[c]={g.range.min,g.range.max,g.color,uint8_t(g.visible),g.smoothWindow};
    }
    Preferences p;
    if(!p.begin(Name,false))return false;
    const bool ok=p.putBytes(Key2,&saved,sizeof saved)==sizeof saved;
    p.end();return ok;
}
