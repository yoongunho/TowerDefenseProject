#pragma once
#include <algorithm>

namespace TDGame {
struct Controls {
    // -1 means empty hands. An inspected tower is not a placement tool.
    int Pick=-1, Focus=-1;
    int Volume=80;
    bool Dragging=false;
    static constexpr float SliderLeft=1094.f, SliderWidth=180.f;

    bool holding() const { return Pick>=0 && Pick<=5; }
    bool tower() const { return Pick>=0 && Pick<5; }
    void clear() { Pick=-1; Focus=-1; }
    void select(int index) { clear(); if(index>=0 && index<=5)Pick=index; }
    void inspect(int slot) { clear(); Focus=slot; }
    void setVolume(int percent) { Volume=std::clamp(percent,0,100); }
    void slide(float x) {
        const float fraction=std::clamp((x-SliderLeft)/SliderWidth,0.f,1.f);
        setVolume(int(fraction*100.f+.5f));
    }
    float thumb() const {return SliderLeft+SliderWidth*(Volume*.01f);}
    float gain() const {return Volume*.01f;}
};
}
