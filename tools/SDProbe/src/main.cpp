// Isolierter ES3C40P-SD-Mount-Test ohne Display, Sensor, Logger oder Dateizugriffe.
// Kein Formatieren, kein Schreiben, keine Logdatei veraendern.
#include <Arduino.h>
#include <SD_MMC.h>
#include <esp_heap_caps.h>

namespace {
constexpr int Clk=38,Cmd=40,D0=39,D1=41,D2=48,D3=47;

bool probe(bool oneBit){
    const int bits=oneBit?1:4;
    Serial.printf("\nTest %d Bit: CLK=%d CMD=%d D0=%d\n",bits,Clk,Cmd,D0);
    const bool pins=oneBit?SD_MMC.setPins(Clk,Cmd,D0):
                           SD_MMC.setPins(Clk,Cmd,D0,D1,D2,D3);
    if(!pins){Serial.println("SetPins FEHLER");return false;}
    if(!SD_MMC.begin("/sdcard",oneBit,false)){
        Serial.println("Mount FEHLER");
        SD_MMC.end();
        return false;
    }
    if(SD_MMC.cardType()==CARD_NONE){
        Serial.println("Karte NICHT ERKANNT");
        SD_MMC.end();
        return false;
    }
    Serial.printf("Mount OK, %d Bit, Karte: %llu MB, FAT-Groesse: %llu MB\n",
                  bits,(unsigned long long)(SD_MMC.cardSize()/1048576ULL),
                  (unsigned long long)(SD_MMC.totalBytes()/1048576ULL));
    SD_MMC.end();
    return true;
}
}
void setup(){
    Serial.begin(115200);
    delay(1500);
    Serial.println("\nES3C40P SDProbe - NUR Mount, keine Schreiboperationen");
    Serial.printf("Interner RAM frei: %lu Bytes, groesster DMA-Block: %lu Bytes\n",
        (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
    const bool ok4=probe(false);
    if(!ok4){
        delay(300);
        if(!probe(true))Serial.println("ERGEBNIS: Beide Mounts fehlgeschlagen.");
        else Serial.println("ERGEBNIS: 1-Bit-Mount erfolgreich.");
    } else Serial.println("ERGEBNIS: 4-Bit-Mount erfolgreich.");
    Serial.println("Test beendet. RESET zum Wiederholen.");
}
void loop(){delay(1000);}
