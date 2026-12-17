#pragma once
#include "AppConfig.h"
class ViewVisibility {
public:
    bool visible(int channel) const { return channel>=0 && channel<cfg::Channels && visible_[channel]; }
    void toggle(int channel) { if(channel>=0 && channel<cfg::Channels) visible_[channel]=!visible_[channel]; }
private:
    bool visible_[cfg::Channels]={true,true,true};
};
