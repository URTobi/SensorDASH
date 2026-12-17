#pragma once
#include <stdint.h>

// Manuell eingestellte lokale Kalenderzeit, ohne automatische Zeitzone/Sommerzeit.
// Der Zeitstempel verwendet die Unix-Zaehlung fuer lokale Kalenderfelder,
// NICHT UTC. Null bedeutet: Zeit unbekannt.
struct CivilDateTime {
    int year,month,day,hour,minute,second;
};
class CivilClock {
public:
    static constexpr uint32_t MinStamp=946684800u; // 2000-01-01
    static constexpr uint32_t MaxStamp=4102444799u; // 2099-12-31 23:59:59
    static bool validStamp(uint32_t stamp){return stamp>=MinStamp && stamp<=MaxStamp;}
    static bool encode(const CivilDateTime& civil,uint32_t& stamp);
    static bool decode(uint32_t stamp,CivilDateTime& civil);
    static CivilDateTime buildDate();
    // Muss regelmaessig aufgerufen werden (< 49 Tage Abstand), auch ohne gesetzte Uhr.
    void update(uint32_t now);
    bool set(uint32_t stamp,uint32_t now);
    uint32_t stamp() const {return stamp_;}
    uint32_t millisecond() const {return stamp_?subMs_:0u;}
private:
    uint32_t stamp_=0,lastMs_=0,subMs_=0;
};
