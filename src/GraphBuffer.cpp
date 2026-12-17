#include "GraphBuffer.h"
#include "GraphSettings.h"

int16_t GraphBuffer::mapY(float value,cfg::Range range) {
    if(!std::isfinite(value) || !GraphSettings::validRange(range)) return cfg::Missing;
    // Pixel 1 (unten) = y319; Pixel 320 (oben) = y0.
    if(value<=range.min) return cfg::Height-1;
    if(value>=range.max) return 0;
    float t=(value-range.min)/(range.max-range.min);
    return cfg::Height-1-int(std::lround(t*(cfg::Height-1)));
}
void GraphBuffer::clear() {
    for(int x=0;x<cfg::Width;++x) points_[x]=Measurements::missing();
    head_=0;
}
void GraphBuffer::push(const Measurements& sample) {
    points_[head_]=sample;head_=(head_+1)%cfg::Width;
}
void GraphBuffer::skip(uint32_t count) {
    if(count>=cfg::Width) {clear();return;}
    while(count--) push(Measurements::missing());
}
float GraphBuffer::valueAt(int x,int channel) const {
    return points_[(head_+x)%cfg::Width].value[channel];
}
int16_t GraphBuffer::yAt(int x,int channel,cfg::Range range) const {
    return mapY(valueAt(x,channel),range);
}
