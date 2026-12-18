#include <Arduino.h>
#include "Display.h"
#include "GraphSmoother.h"

Display::Display() : frame_(this) {
    auto b = bus_.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 0;
    b.freq_write = cfg::SpiHz;
    b.freq_read = 12000000;
    b.spi_3wire = false;
    b.use_lock = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = cfg::LcdSck;
    b.pin_mosi = cfg::LcdMosi;
    b.pin_miso = cfg::LcdMiso;
    b.pin_dc = cfg::LcdDc;
    bus_.config(b);

    panel_.setBus(&bus_);
    auto p = panel_.config();
    p.pin_cs = cfg::LcdCs;
    p.pin_rst = -1;
    p.pin_busy = -1;
    p.memory_width = p.panel_width = cfg::PanelWidth;
    p.memory_height = p.panel_height = cfg::PanelHeight;
    p.offset_x = p.offset_y = p.offset_rotation = 0;
    p.readable = false;
    p.invert = true;
    p.rgb_order = true;
    p.bus_shared = false;
    panel_.config(p);
    setPanel(&panel_);
}
bool Display::beginScreen() {
    pinMode(cfg::BacklightPin, OUTPUT);
    digitalWrite(cfg::BacklightPin, LOW);
    if (!init()) { Serial.println("LCD-Initialisierung fehlgeschlagen."); return false; }
    setRotation(cfg::Rotation);
    if (width() != cfg::Width || height() != cfg::Height) {
        Serial.println("Unerwartete LCD-Aufloesung.");
        return false;
    }
    fillScreen(0x0000);
    digitalWrite(cfg::BacklightPin, HIGH);
    frame_.setPsram(true);
    frame_.setColorDepth(16);
    spriteReady_ = frame_.createSprite(cfg::Width, cfg::Height) != nullptr;
    Serial.println(spriteReady_ ? "Livegraph mit Sprite" : "Livegraph direkt (ohne Sprite)");
    Serial.printf("LCD: %d x %d\n", width(), height());
    return true;
}

void Display::render(const GraphBuffer& graph,const Measurements& sample,const UI& ui,
                     const LogInfo& log,const HistoryBuffer* history,uint32_t localStamp) {
    lgfx::LovyanGFX* canvas = spriteReady_ ? static_cast<lgfx::LovyanGFX*>(&frame_) :
                                            static_cast<lgfx::LovyanGFX*>(this);
    if (!spriteReady_) startWrite();
    canvas->fillScreen(0x0000);
    if (ui.isGraphPage()) {
        for (int c = 0; c < cfg::Channels; ++c) {
            if (!ui.channelVisible(c)) continue;
            const auto& style=ui.settings().style(c);
            const auto range=style.range;
            const uint16_t color=style.color;
            GraphSmoother smoother(style.smoothWindow);
            int previous = cfg::Missing;
            if(ui.isHistory()) {
                // In der Logansicht: Mittelwert-Linie und Min/Max pro Spalte.
                if(!history || log.history!=HistoryState::Ready) continue;
                for(int x=0;x<cfg::Width;++x) {
                    const auto& b=history->at(x,c);
                    if(!b.count){previous=cfg::Missing;smoother.reset();continue;}
                    // Historie: Smooth auf die Spaltenmittelwerte anwenden.
                    // Rohe Min/Max-Spitzen nur bei Smooth AUS, sonst wuerden
                    // sie die glaettete Kurve ueberdecken.
                    if(style.smoothWindow==1){
                        const int top=GraphBuffer::mapY(b.max,range);
                        const int bottom=GraphBuffer::mapY(b.min,range);
                        if(top>=0 && bottom>=top)
                            canvas->drawFastVLine(x,top,bottom-top+1,color);
                    }
                    const int y=GraphBuffer::mapY(smoother.push(b.mean()),range);
                    if(y>=0){
                        if(previous>=0)canvas->drawLine(x-1,previous,x,y,color);
                        else canvas->drawPixel(x,y,color);
                    }
                    previous=y;
                }
            } else {
                for (int x = 0; x < cfg::Width; ++x) {
                    int y = GraphBuffer::mapY(smoother.push(graph.valueAt(x,c)),range);
                    if (y != cfg::Missing) {
                        if (previous != cfg::Missing) canvas->drawLine(x - 1, previous, x, y, color);
                        else canvas->drawPixel(x, y, color);
                    }
                    previous = y;
                }
            }
        }
    }

    // Senkrechter, gestrichelter Cursor. Keine Aenderung des Graph-Mappings.
    const int cursorX=ui.cursorX();
    if(cursorX>=0 && history && log.history==HistoryState::Ready){
        for(int y=63;y<cfg::Height;y+=7)
            canvas->drawFastVLine(cursorX,y,(cfg::Height-y<4?cfg::Height-y:4),0xBDF7);
    }

    // Obere Zeile immer Live-Rohwerte, darunter optional der Log-Cursor.
    ui.render(*canvas,sample,log,history,localStamp);
    if (spriteReady_) frame_.pushSprite(0, 0);
    else endWrite();
}
