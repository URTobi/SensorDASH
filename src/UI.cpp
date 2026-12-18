#include "UI.h"
#include <cstdio>

namespace {
constexpr uint16_t Black=0x0000, White=0xFFFF, Gray=0xBDF7, Border=0x632C, ButtonFill=0x2125;
const char* const ChannelLabels[cfg::Channels]={"Temperatur","Luftfeuchte","Luftdruck"};
const char* const PeriodLabel[]={"Letzte Stunde","Letzte 4 h","Letzte 12 h","Letzte 24 h","Letzte 7 Tage"};
constexpr uint32_t PeriodSeconds[]={3600,14400,43200,86400,604800};

// 16 gut voneinander unterscheidbare RGB565-Farben; Schwarz ist Hintergrund.
constexpr uint16_t Palette[]={
    0xF800,0x001F,0x07E0,0xFFE0,
    0x07FF,0xF81F,0xFD20,0xFFFF,
    0x5DFF,0xAFE5,0xFBB7,0xA81F,
    0x07F0,0xFCE0,0xBDF7,0x7FE0
};
constexpr int ColorCount=sizeof(Palette)/sizeof(Palette[0]);
constexpr TouchRect ViewButton{24,272,132,38};
constexpr TouchRect LogButton{174,272,132,38};
constexpr TouchRect SettingsButton{324,272,132,38};
constexpr TouchRect Back{174,272,132,38}, LiveButton{324,272,132,38};
constexpr TouchRect Cancel{20,272,210,38}, Save{250,272,210,38};
constexpr TouchRect Flush{250,161,210,36}, EjectButton{20,202,440,34};
constexpr TouchRect TimeButton{20,110,210,68}, SmoothButton{250,110,210,68};
constexpr uint8_t SmoothWindows[]={1,3,5,10};
const char* const SmoothLabels[]={"Aus","3","5","10"};
constexpr TouchRect SmoothOption(int c,int i){return {204+i*62,82+c*60,58,36};}
constexpr TouchRect TimeField(int i){return {20+(i%3)*150,104+(i/3)*80,140,42};}
const char* const TimeLabels[]={"Tag","Monat","Jahr","Stunde","Minute","Sekunde"};
const int FieldMin[]={1,1,2000,0,0,0}, FieldMax[]={31,12,2099,23,59,59};
constexpr TouchRect ViewRow(int c){return {25,76+c*60,430,48};}
constexpr TouchRect ColorButton(int c){return {281,82+c*60,80,36};}
constexpr TouchRect MapButton(int c){return {367,82+c*60,80,36};}
constexpr TouchRect ToggleButton(int c){return {211,82+c*60,64,36};}
constexpr TouchRect PeriodRect(int i){return {20+(i%2)*230,73+(i/2)*44,210,36};}
constexpr TouchRect RangeField(bool min){return {min?20:250,122,210,55};}
constexpr TouchRect Swatch(int i){return {24+(i%4)*112,73+(i/4)*42,100,34};}
constexpr TouchRect KeyRect(int i){return {20+(i%4)*112,110+(i/4)*39,104,34};}
const char* const KeyLabels[]={"7","8","9","DEL","4","5","6","CLR","1","2","3","+/-","0",".","Cancel","OK"};
constexpr int KeyDigits[]={7,8,9,-1,4,5,6,-1,1,2,3,-1,0,-1,-1,-1};

void drawMetric(lgfx::LovyanGFX& c,int channel,const char* text,uint16_t color,bool degree=false,int y=5) {
    c.setTextDatum(lgfx::textdatum_t::top_left);
    c.setTextSize(2);
    int width=c.textWidth(text);
    if(width>150){c.setTextSize(1);width=c.textWidth(text);}
    const int center=(2*channel+1)*cfg::Width/6;
    const int x=center-width/2;
    c.fillRoundRect(x-4,y-3,width+8,22,3,Black);
    c.setTextColor(color,Black);
    c.drawString(text,x,y);
    if(degree){
        const int ch=c.textWidth("C");
        c.drawCircle(x+width-2*ch+ch/2,y+3,2,color);
    }
}
void textAt(lgfx::LovyanGFX& c,int x,int y,const char* s,uint16_t color=White,int size=2) {
    c.setTextDatum(lgfx::textdatum_t::top_left);
    c.setTextColor(color,Black);
    c.setTextSize(size);
    c.drawString(s,x,y);
}
void button(lgfx::LovyanGFX& c,TouchRect r,const char* label,uint16_t fill=ButtonFill) {
    c.fillRoundRect(r.x,r.y,r.w,r.h,5,fill);
    c.drawRoundRect(r.x,r.y,r.w,r.h,5,Border);
    c.setTextDatum(lgfx::textdatum_t::middle_center);
    c.setTextColor(White,fill);
    c.setTextSize(2);
    if(c.textWidth(label)>r.w-8)c.setTextSize(1);
    c.drawString(label,r.x+r.w/2,r.y+r.h/2);
}
void header(lgfx::LovyanGFX& c,const Measurements& s,const GraphSettings& settings,int y=5) {
    char text[32];
    if(s.valid(cfg::Temperature)) snprintf(text,sizeof text,"T %.1f  C",s.value[cfg::Temperature]);
    else snprintf(text,sizeof text,"T --  C");
    drawMetric(c,cfg::Temperature,text,settings.style(cfg::Temperature).color,true,y);

    if(s.valid(cfg::Humidity)) snprintf(text,sizeof text,"rH %.1f %%",s.value[cfg::Humidity]);
    else snprintf(text,sizeof text,"rH -- %%");
    drawMetric(c,cfg::Humidity,text,settings.style(cfg::Humidity).color,false,y);

    if(s.valid(cfg::Pressure)) snprintf(text,sizeof text,"P %.1f hPa",s.value[cfg::Pressure]);
    else snprintf(text,sizeof text,"P -- hPa");
    drawMetric(c,cfg::Pressure,text,settings.style(cfg::Pressure).color,false,y);
}
// zweite Kopfzeile nur waehrend eines aktiven Cursors; echte SD-Rohwerte.
void cursorHeader(lgfx::LovyanGFX& c,const GraphSettings& settings,
                  const HistoryBuffer* history,int x){
    // Full-width schwarzer Streifen, damit keine Linien durch die Ziffern laufen.
    c.fillRect(0,24,cfg::Width,39,Black);
    const auto* point=history?history->pointAt(x):nullptr;
    header(c,point?point->sample:Measurements::missing(),settings,28);
    char b[80];
    if(!history || !history->cursorAvailable()){
        snprintf(b,sizeof b,"LOG: Cursor-RAM fehlt | oben LIVE");
    } else if(!point){
        snprintf(b,sizeof b,"LOG: Keine Messwerte an dieser Stelle | oben LIVE");
    } else {
        CivilDateTime t{};
        if(CivilClock::decode(point->localStamp,t)){
            snprintf(b,sizeof b,"LOG: %02d.%02d.%04d %02d:%02d:%02d.%03lu | Rohwert | oben LIVE",
                t.day,t.month,t.year,t.hour,t.minute,t.second,
                (unsigned long)point->localMs);
        } else {
            // Relative Betriebszeit des exakt ausgewaehlten Records zum Snapshot-Ende.
            const uint64_t delta=history->end()-point->tickMs,sec=delta/1000u;
            snprintf(b,sizeof b,"LOG: -%02lu:%02lu:%02lu.%03lu Betriebszeit | Rohwert | oben LIVE",
                     (unsigned long)(sec/3600u),(unsigned long)((sec/60u)%60u),
                     (unsigned long)(sec%60u),(unsigned long)(delta%1000u));
        }
    }
    textAt(c,6,53,b,Gray,1);
}
const char* sdLabel(SdState state) {
    switch(state) {
        case SdState::Ready:return "SD bereit";
        case SdState::Writing:return "SD schreibt";
        case SdState::Error:return "SD Schreibfehler (Retry)";
        case SdState::PinError:return "SD Pin-Konfiguration fehlgeschlagen";
        case SdState::MountError:return "SD Mount fehlgeschlagen (4/1 Bit)";
        case SdState::NoCard:return "SD Karte nicht erkannt";
        case SdState::FileError:return "SD Logdatei nicht lesbar";
        case SdState::RamError:return "SD RAM zu klein";
        case SdState::WorkerError:return "SD Worker-Start fehlgeschlagen";
        default:return "SD nicht verfuegbar";
    }
}
void logStatus(lgfx::LovyanGFX& c,const LogInfo& info,int y){
    char b[80];
    uint16_t color=0xFFE0;
    switch(info.eject){
        case EjectState::Requested:
        case EjectState::Flushing:
            snprintf(b,sizeof b,"SD wird freigegeben - NICHT entnehmen");break;
        case EjectState::Failed:
            snprintf(b,sizeof b,"Auswurf fehlgeschlagen - NICHT entnehmen");color=0xF800;break;
        case EjectState::Safe:
            snprintf(b,sizeof b,"SD kann entnommen werden | Log pausiert");color=0x07E0;break;
        case EjectState::None:
            if(sdOperational(info.sd) && info.busBits)
                snprintf(b,sizeof b,"%s (%u Bit)%s",sdLabel(info.sd),unsigned(info.busBits),
                         info.history==HistoryState::Loading?" | Historie laedt":"");
            else snprintf(b,sizeof b,"%s",sdLabel(info.sd));
            if(info.sd==SdState::Ready)color=0x07E0;
            break;
    }
    textAt(c,20,y,b,color,1);
    snprintf(b,sizeof b,"Puffer: %lu   Gespeichert: %lu   Verloren: %lu",
        (unsigned long)info.pending,(unsigned long)info.written,(unsigned long)info.dropped);
    textAt(c,20,y+13,b,Gray,1);
}
}

void UI::setNotice(const char* message){snprintf(notice_,sizeof notice_,"%s",message);}
void UI::onSettingsSaved(bool ok){
    storageDirty_=!ok;
    setNotice(ok?"Gespeichert":"NVS-Fehler: Aenderungen nur im RAM");
}
void UI::onTimeSaved(bool ok){
    setNotice(ok?"Uhr gestellt":"Uhrzeit ungueltig");
}
void UI::openSettings(){page_=Page::Settings;clearNotice();}
void UI::openMapping(int channel){
    channel_=channel;draftRange_=settings_.style(channel).range;
    page_=Page::Mapping;clearNotice();
}
void UI::openSmooth(){
    for(int c=0;c<cfg::Channels;++c)draftSmooth_[c]=settings_.style(c).smoothWindow;
    page_=Page::Smooth;clearNotice();
}
void UI::openTime(uint32_t localStamp){
    CivilDateTime c;
    if(!CivilClock::decode(localStamp,c))c=CivilClock::buildDate();
    timeDraft_[0]=c.day;timeDraft_[1]=c.month;timeDraft_[2]=c.year;
    timeDraft_[3]=c.hour;timeDraft_[4]=c.minute;timeDraft_[5]=c.second;
    page_=Page::Time;clearNotice();
}
void UI::openTimeKeypad(int field){
    timeField_=field;entry_.begin(float(timeDraft_[field]));
    page_=Page::TimeKeypad;clearNotice();
}
void UI::openColor(int channel){
    channel_=channel;draftColor_=settings_.style(channel).color;page_=Page::Color;clearNotice();
}
void UI::openKeypad(bool editMin){
    editingMin_=editMin;
    entry_.begin(editMin?draftRange_.min:draftRange_.max);
    page_=Page::Keypad;clearNotice();
}

UiInputResult UI::onTouchEvent(const TouchEvent& event,uint32_t now,const LogInfo& info,uint32_t localStamp){
    const UiAction none{UiActionType::None,0,0};
    const bool ready=isHistory() && info.history==HistoryState::Ready;
    if(event.phase==TouchPhase::Down){
        cursor_.reset();
        const auto p=event.point;
        const bool menuButton=overlay_.visible() &&
            (ViewButton.contains(p) || LogButton.contains(p) || SettingsButton.contains(p));
        if(ready && !menuButton){
            // Tap erst bei Up ausfuehren. Ein Hold soll nicht das Menue oeffnen.
            cursor_.begin(p,now);
            return {none,false};
        }
        // Live und alle Menues behalten die bisherige Down-Bedienung.
        return {onTouch(p,now,info,localStamp),true};
    }
    if(!cursor_.tracking())return {none,false};
    if(!ready || event.phase==TouchPhase::Cancel){
        const bool changed=cursor_.active();
        cursor_.reset();
        return {none,changed};
    }
    if(event.phase==TouchPhase::Held){
        const bool changed=cursor_.hold(event.point,now);
        if(cursor_.active())overlay_.hide();
        return {none,changed};
    }
    // Up: Cursor ausblenden; nur echte kurze Taps zeigen das Menue.
    const bool visible=cursor_.active();
    if(cursor_.release(now)){
        // Nur den Tap zum Einblenden verwenden; nie durch ein zwischenzeitlich
        // eingeblendetes Menue versehentlich einen Button ausloesen.
        overlay_.onTouch(now);
        return {none,true};
    }
    return {none,visible};
}

UiAction UI::onTouch(TouchPoint point,uint32_t now,const LogInfo& info,uint32_t localStamp) {
    UiAction action{UiActionType::None,0,0};
    if(isGraphPage()){
        // Erster Tap blendet nur die drei Buttons ein.
        if(!overlay_.visible()){overlay_.onTouch(now);return action;}
        overlay_.onTouch(now);
        if(ViewButton.contains(point)){origin_=page_;page_=Page::View;clearNotice();}
        else if(LogButton.contains(point)){origin_=page_;page_=Page::Log;clearNotice();}
        else if(SettingsButton.contains(point)){origin_=page_;openSettings();}
        return action;
    }
    if(page_==Page::View){
        if(Back.contains(point))backToGraph(now);
        else for(int c=0;c<cfg::Channels;++c){
            if(ColorButton(c).contains(point)){openColor(c);break;}
            if(MapButton(c).contains(point)){openMapping(c);break;}
            if(ViewRow(c).contains(point)){
                settings_.toggle(c);action.type=UiActionType::SaveSettings;break;
            }
        }
    } else if(page_==Page::Color){
        if(Cancel.contains(point)){page_=Page::View;clearNotice();}
        else if(Save.contains(point)){
            if((draftColor_!=settings_.style(channel_).color || storageDirty_) && settings_.setColor(channel_,draftColor_))
                action.type=UiActionType::SaveSettings;
            page_=Page::View;clearNotice();
        } else for(int i=0;i<ColorCount;++i)
            if(Swatch(i).contains(point)){draftColor_=Palette[i];clearNotice();break;}
    } else if(page_==Page::Settings){
        if(Back.contains(point))backToGraph(now);
        else if(TimeButton.contains(point))openTime(localStamp);
        else if(SmoothButton.contains(point))openSmooth();
    } else if(page_==Page::Mapping){
        if(Cancel.contains(point)){page_=Page::View;clearNotice();}
        else if(Save.contains(point)){
            if(!GraphSettings::validRange(draftRange_))setNotice("Min muss kleiner als Max sein");
            else {
                const auto old=settings_.style(channel_).range;
                const bool changed=old.min!=draftRange_.min || old.max!=draftRange_.max;
                settings_.setRange(channel_,draftRange_);
                if(changed || storageDirty_)action.type=UiActionType::SaveSettings;
                else setNotice("Keine Aenderung");
                page_=Page::View;
            }
        } else if(RangeField(true).contains(point))openKeypad(true);
        else if(RangeField(false).contains(point))openKeypad(false);
    } else if(page_==Page::Smooth){
        if(Cancel.contains(point))openSettings();
        else if(Save.contains(point)){
            bool changed=false;
            for(int c=0;c<cfg::Channels;++c){
                changed|=settings_.style(c).smoothWindow!=draftSmooth_[c];
                settings_.setSmooth(c,draftSmooth_[c]);
            }
            if(changed || storageDirty_)action.type=UiActionType::SaveSettings;
            else setNotice("Keine Aenderung");
        } else {
            for(int c=0;c<cfg::Channels;++c)
                for(int i=0;i<4;++i)
                    if(SmoothOption(c,i).contains(point)){
                        draftSmooth_[c]=SmoothWindows[i];clearNotice();
                        return action;
                    }
        }
    } else if(page_==Page::Time){
        if(Cancel.contains(point))openSettings();
        else if(Save.contains(point)){
            CivilDateTime c{timeDraft_[2],timeDraft_[1],timeDraft_[0],
                            timeDraft_[3],timeDraft_[4],timeDraft_[5]};
            uint32_t stamp=0;
            if(CivilClock::encode(c,stamp))action={UiActionType::SetTime,stamp,0};
            else setNotice("Ungueltiges Datum oder Uhrzeit");
        } else for(int i=0;i<6;++i)if(TimeField(i).contains(point)){openTimeKeypad(i);break;}
    } else if(page_==Page::Keypad || page_==Page::TimeKeypad){
        const bool time=page_==Page::TimeKeypad;
        for(int i=0;i<16;++i){
            if(!KeyRect(i).contains(point))continue;
            clearNotice();
            if(KeyDigits[i]>=0)entry_.digit(KeyDigits[i]);
            else switch(i){
                case 3:entry_.erase();break;
                case 7:entry_.clear();break;
                case 11:if(!time)entry_.sign();break;
                case 13:if(!time)entry_.decimal();break;
                case 14:page_=time?Page::Time:Page::Mapping;break;
                case 15:{
                    float value=0;
                    if(!entry_.value(value)){setNotice("Ungueltige Zahl");break;}
                    if(time){
                        if(value<FieldMin[timeField_] || value>FieldMax[timeField_] ||
                           value!=float(int(value))){
                            snprintf(notice_,sizeof notice_,"Erlaubt: %d bis %d",
                                     FieldMin[timeField_],FieldMax[timeField_]);break;
                        }
                        timeDraft_[timeField_]=int(value);
                        page_=Page::Time;
                    } else {
                        if(editingMin_)draftRange_.min=value;
                        else draftRange_.max=value;
                        page_=Page::Mapping;
                    }
                    break;
                }
                default:break;
            }
            break;
        }
    } else if(page_==Page::Log){
        if(Back.contains(point))backToGraph(now);
        else if(origin_==Page::History && LiveButton.contains(point)){
            page_=origin_=Page::Live;overlay_.onTouch(now);
        } else if(EjectButton.contains(point) && sdCanEject(info))action.type=UiActionType::Eject;
        else if(Flush.contains(point) && sdCanOperate(info))action.type=UiActionType::Flush;
        else if(sdCanOperate(info) && info.history!=HistoryState::Loading){
            for(int i=0;i<5;++i){
                if(PeriodRect(i).contains(point)){action={UiActionType::History,PeriodSeconds[i],i};break;}
            }
        }
    }
    return action;
}
void UI::openHistory(int period,uint32_t now){
    if(period<0 || period>=5)return;
    cursor_.reset();
    period_=period;page_=origin_=Page::History;overlay_.onTouch(now);
}

void UI::render(lgfx::LovyanGFX& canvas,const Measurements& sample,const LogInfo& info,
                const HistoryBuffer* history,uint32_t localStamp) const {
    canvas.setFont(&lgfx::fonts::Font0);
    header(canvas,sample,settings_);
    if(isGraphPage()){
        if(isHistory()){
            char b[70];
            if(cursorX()>=0 && info.history==HistoryState::Ready){
                cursorHeader(canvas,settings_,history,cursorX());
            } else {
                snprintf(b,sizeof b,"LOG: %s | Zahlen live",PeriodLabel[period_]);
                canvas.setTextSize(1);
                canvas.fillRect(0,27,canvas.textWidth(b)+12,12,Black);
                textAt(canvas,6,27,b,Gray,1);
            }
            if(info.history==HistoryState::Loading){
                snprintf(b,sizeof b,"Lade Log: %lu %%",(unsigned long)info.progress);
                textAt(canvas,25,154,b);
            } else if(info.history==HistoryState::Error)textAt(canvas,25,154,"SD-Log nicht lesbar",0xF800);
            else if(info.history==HistoryState::Cancelled)textAt(canvas,25,154,"Log-Lesen abgebrochen",Gray);
            else if(info.history==HistoryState::Ready && (!history || !history->samples()))
                textAt(canvas,25,154,"Keine Messwerte",Gray);
        }
        if(overlay_.visible()){
            button(canvas,ViewButton,"View");button(canvas,LogButton,"Log");button(canvas,SettingsButton,"Settings");
        }
        return;
    }

    if(page_==Page::View){
        textAt(canvas,25,43,"View");
        for(int c=0;c<cfg::Channels;++c){
            TouchRect r=ViewRow(c);
            const auto& g=settings_.style(c);
            canvas.fillRoundRect(r.x,r.y,r.w,r.h,5,ButtonFill);
            canvas.drawRoundRect(r.x,r.y,r.w,r.h,5,Border);
            canvas.fillRect(r.x+14,r.y+15,18,18,g.color);
            canvas.setTextDatum(lgfx::textdatum_t::top_left);
            canvas.setTextColor(White,ButtonFill);
            canvas.setTextSize(2);
            canvas.drawString(ChannelLabels[c],r.x+45,r.y+15);
            button(canvas,ColorButton(c),"Farbe");
            button(canvas,ToggleButton(c),g.visible?"AN":"AUS",g.visible?0x23A7:0x4208);
            button(canvas,MapButton(c),"Map");
        }
        if(*notice_)textAt(canvas,25,252,notice_,Gray,1);
        button(canvas,Back,"Zurueck");
    } else if(page_==Page::Color){
        char b[48];snprintf(b,sizeof b,"Farbe: %s",ChannelLabels[channel_]);
        textAt(canvas,24,43,b);
        for(int i=0;i<ColorCount;++i){
            const auto r=Swatch(i);
            canvas.fillRoundRect(r.x,r.y,r.w,r.h,4,Palette[i]);
            if(Palette[i]==draftColor_){
                canvas.drawRoundRect(r.x,r.y,r.w,r.h,4,White);
                canvas.drawRoundRect(r.x+2,r.y+2,r.w-4,r.h-4,3,Black);
                canvas.drawRoundRect(r.x+4,r.y+4,r.w-8,r.h-8,2,White);
            } else canvas.drawRoundRect(r.x,r.y,r.w,r.h,4,Border);
        }
        textAt(canvas,24,245,"Farbe waehlen und speichern",Gray,1);
        button(canvas,Cancel,"Cancel");button(canvas,Save,"Save");
    } else if(page_==Page::Settings){
        textAt(canvas,25,43,"Settings");
        button(canvas,TimeButton,"Time");
        button(canvas,SmoothButton,"Smooth");
        button(canvas,Back,"Zurueck");
    } else if(page_==Page::Mapping){
        char b[48];
        snprintf(b,sizeof b,"Map: %s",ChannelLabels[channel_]);
        textAt(canvas,25,39,b,settings_.style(channel_).color);
        textAt(canvas,24,101,"Min (Pixel 1)",Gray,1);
        textAt(canvas,254,101,"Max (Pixel 320)",Gray,1);
        snprintf(b,sizeof b,"%.8g",draftRange_.min);button(canvas,RangeField(true),b);
        snprintf(b,sizeof b,"%.8g",draftRange_.max);button(canvas,RangeField(false),b);
        if(*notice_)textAt(canvas,25,248,notice_,Gray,1);
        else textAt(canvas,25,248,"Min = unten | Max = oben",Gray,1);
        button(canvas,Cancel,"Zurueck");button(canvas,Save,"Save");
    } else if(page_==Page::Smooth){
        textAt(canvas,25,39,"Settings / Smooth");
        textAt(canvas,25,63,"Fenster: Live-Messwerte / Log-Spalten",Gray,1);
        for(int c=0;c<cfg::Channels;++c){
            const auto r=ViewRow(c);
            const auto& g=settings_.style(c);
            canvas.fillRoundRect(r.x,r.y,r.w,r.h,5,ButtonFill);
            canvas.drawRoundRect(r.x,r.y,r.w,r.h,5,Border);
            canvas.fillRect(r.x+14,r.y+15,18,18,g.color);
            canvas.setTextDatum(lgfx::textdatum_t::top_left);
            canvas.setTextColor(White,ButtonFill);
            canvas.setTextSize(2);
            canvas.drawString(ChannelLabels[c],r.x+45,r.y+15);
            for(int i=0;i<4;++i)
                button(canvas,SmoothOption(c,i),SmoothLabels[i],
                       draftSmooth_[c]==SmoothWindows[i]?0x23A7:ButtonFill);
        }
        if(*notice_)textAt(canvas,25,252,notice_,Gray,1);
        else textAt(canvas,25,252,"Nur Anzeige | SD-Messwerte bleiben unveraendert",Gray,1);
        button(canvas,Cancel,"Zurueck");button(canvas,Save,"Save");
    } else if(page_==Page::Time){
        textAt(canvas,25,39,"Settings / Time");
        char b[80];CivilDateTime c;
        if(CivilClock::decode(localStamp,c))
            snprintf(b,sizeof b,"Aktuell: %02d.%02d.%04d  %02d:%02d:%02d",
                c.day,c.month,c.year,c.hour,c.minute,c.second);
        else snprintf(b,sizeof b,"Uhr nicht gesetzt - Datum/Uhrzeit eingeben");
        textAt(canvas,20,65,b,Gray,1);
        for(int i=0;i<6;++i){
            const auto r=TimeField(i);
            textAt(canvas,r.x+4,r.y-17,TimeLabels[i],Gray,1);
            snprintf(b,sizeof b,i==2?"%04d":"%02d",timeDraft_[i]);
            button(canvas,r,b);
        }
        if(*notice_)textAt(canvas,20,248,notice_,Gray,1);
        else textAt(canvas,20,248,"Lokale Zeit | nach Neustart erneut einstellen",Gray,1);
        button(canvas,Cancel,"Zurueck");button(canvas,Save,"Save");
    } else if(page_==Page::Keypad || page_==Page::TimeKeypad){
        const bool time=page_==Page::TimeKeypad;
        char b[80];
        if(time)snprintf(b,sizeof b,"%s (%d - %d)",TimeLabels[timeField_],
                         FieldMin[timeField_],FieldMax[timeField_]);
        else snprintf(b,sizeof b,"%s / %s",ChannelLabels[channel_],editingMin_?"Min (Pixel 1)":"Max (Pixel 320)");
        textAt(canvas,22,38,b);
        const TouchRect display{20,65,440,36};
        canvas.fillRoundRect(display.x,display.y,display.w,display.h,5,ButtonFill);
        canvas.drawRoundRect(display.x,display.y,display.w,display.h,5,Border);
        canvas.setTextSize(2);canvas.setTextDatum(lgfx::textdatum_t::middle_center);
        canvas.setTextColor(White,ButtonFill);
        canvas.drawString(entry_.text()[0]?entry_.text():"_",display.x+display.w/2,display.y+display.h/2);
        for(int i=0;i<16;++i){
            if(time && (i==11 || i==13))continue; // Ganzzahlfelder.
            button(canvas,KeyRect(i),KeyLabels[i],i==15?0x23A7:ButtonFill);
        }
        if(*notice_)textAt(canvas,20,272,notice_,0xFFE0,1);
    } else if(page_==Page::Log){
        textAt(canvas,25,43,"Log");
        constexpr uint16_t disabled=0x3186, amber=0xA380;
        for(int i=0;i<5;++i)
            button(canvas,PeriodRect(i),PeriodLabel[i],
                   sdCanOperate(info) && info.history!=HistoryState::Loading?ButtonFill:disabled);
        button(canvas,Flush,"Speichern",sdCanOperate(info)?ButtonFill:disabled);
        switch(info.eject){
            case EjectState::Requested:
            case EjectState::Flushing:button(canvas,EjectButton,"Bitte warten",disabled);break;
            case EjectState::Failed:button(canvas,EjectButton,"Retry Eject",amber);break;
            case EjectState::Safe:button(canvas,EjectButton,"Ausgeworfen - Neustart zum Loggen",0x23A7);break;
            case EjectState::None:button(canvas,EjectButton,"Safely Eject",sdCanEject(info)?amber:disabled);break;
        }
        logStatus(canvas,info,240);
        button(canvas,Back,"Zurueck");
        if(origin_==Page::History)button(canvas,LiveButton,"Live");
    }
}
