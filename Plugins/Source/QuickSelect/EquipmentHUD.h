#pragma once
#include <algorithm>
#include <cmath>

namespace equipment {
// Stock ten-sided plates have a vertex on the right, with flat top and bottom.
// At 1440p the settled selected tile has a 64px weapon / 54px tool radius.
struct Point {float x,y;};
constexpr Point corners[]={
    {1,0},{.809017f,.587785f},{.309017f,.951057f},{-.309017f,.951057f},
    {-.809017f,.587785f},{-1,0},{-.809017f,-.587785f},{-.309017f,-.951057f},
    {.309017f,-.951057f},{.809017f,-.587785f}
};
constexpr float radius(bool tool){return tool?65.f:77.5f;}
// Icon placement in the stock weapon and tool slots, relative to their radius.
struct Icon {float x,y,half;};
inline Icon icon(int tile,float r){
    return {.012f*r,.021f*r,(tile==0?.85f:.88f)*r};
}
struct Tint {int r,g,b,a;};
struct Style {Tint fill;int ink;};
inline float ease(float age,float start,float end){
    const float t=std::clamp((age-start)/(end-start),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline int mix(int a,int b,float t){return int(float(a)+float(b-a)*t+.5f);}
inline Tint blend(Tint a,Tint b,float t){
    return {mix(a.r,b.r,t),mix(a.g,b.g,t),mix(a.b,b.b,t),mix(a.a,b.a,t)};
}
inline Style style(bool selected,float age){
    constexpr Tint highlight{34,164,194,166},normal{0,20,28,205},idle{29,43,50,150};
    // Each selection restarts the pulse. The original 1.7s timeout stays in the ASI.
    const float quiet=ease(age,985.f,1390.f);
    const auto lit=selected?blend(highlight,normal,ease(age,560.f,1010.f)):normal;
    return {blend(lit,idle,quiet),mix(238,107,quiet)};
}
}
