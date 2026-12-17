#pragma once
#include <LovyanGFX.hpp>
#include "GraphBuffer.h"
#include "HistoryBuffer.h"
#include "UI.h"

class Display : public lgfx::LGFX_Device {
public:
    Display();
    bool beginScreen();
    void render(const GraphBuffer& graph,const Measurements& sample,const UI& ui,
                const LogInfo& log,const HistoryBuffer* history,uint32_t localStamp);
private:
    lgfx::Bus_SPI bus_;
    lgfx::Panel_ST7796 panel_;
    lgfx::LGFX_Sprite frame_;
    bool spriteReady_ = false;
};
