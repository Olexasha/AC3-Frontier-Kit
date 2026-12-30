// Build-time bilingual atlas. The add-on itself does not use GDI+.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <algorithm>
#include <cstdio>
#include <cmath>
using std::min;
using std::max;
#include <gdiplus.h>
#include "HudFrame.h"
#include "Cycle.h"
#include "Glyphs.h"
#pragma comment(lib,"gdiplus.lib")
using namespace Gdiplus;
using namespace qhud;
static_assert(qs::count==25 && columns*rows>=29);
static bool english=false;
static const wchar_t* caption(qs::Item i) {
    if(english) {
        if(!i.tool) switch(i.id) {
            case 0:return L"Fists";case 1:return L"Hidden Blades";case 2:return L"Sword";
            case 3:return L"Heavy Axe";case 4:return L"Tomahawk";case 7:return L"Musket";
            case 8:return L"Club";case 9:return L"Dagger";
        }
        switch(i.id) {
            case 1:return L"Pistol";case 2:return L"Pistol II";case 3:return L"Bow";
            case 4:return L"Rope Dart";case 5:return L"Smoke Bomb";case 6:return L"Poison Dart";
            case 8:return L"Trip Mine";case 9:return L"Snare";case 10:return L"Bait";
            case 11:return L"Salt";case 12:return L"Whistle";case 13:return L"Coins";
            case 14:return L"Apple of Eden";case 17:return L"Wolf";case 18:return L"Eagle";
            case 19:return L"Bear";case 25:return L"Round Shot";case 26:return L"Chain Shot";
            case 27:return L"Grapeshot";case 28:return L"Heated Shot";default:return L"Tool";
        }
    }

    if(!i.tool) switch(i.id){
        case 0:return L"Кулаки";case 1:return L"Скрытые клинки";
        case 2:return L"Сабля";case 3:return L"Двуручный топор";case 4:return L"Томагавк";
        case 7:return L"Мушкет";case 8:return L"Дубина";case 9:return L"Кинжал";
    }
    switch(i.id){
        case 1:return L"Пистолет";case 2:return L"Пистолет II";case 3:return L"Лук";
        case 4:return L"Шэнбяо";case 5:return L"Дымовая бомба";case 6:return L"Ядовитые дротики";
        case 8:return L"Мина";case 9:return L"Ловушка";case 10:return L"Приманка";
        case 11:return L"Соль";
        case 12:return L"Свисток";case 13:return L"Монеты";case 14:return L"Яблоко Эдема";
        case 17:return L"Волк";case 18:return L"Орёл";case 19:return L"Медведь";
        case 25:return L"Ядра";case 26:return L"Книппели";
        case 27:return L"Картечь";case 28:return L"Калёные ядра";
        default:return L"Устройство";
    }
}
static void tile(Graphics& g,qs::Item s) {
    const Color blue(255,131,222,228);
    const Color gold(255,248,203,125);
    Color key=s.tool?gold:blue;
    Point frame[]={{131,9},{157,9},{225,77},{225,103},{157,171},{131,171},{63,103},{63,77}};
    LinearGradientBrush fill(Point(144,8),Point(144,178),Color(225,27,51,63),Color(242,5,17,26));
    Pen shadow(Color(125,2,12,17),7.f), hair(Color(196,220,239,236),2.f), accent(key,4.f);
    g.DrawPolygon(&shadow,frame,8);g.FillPolygon(&fill,frame,8);g.DrawPolygon(&hair,frame,8);
    Point bezel[]={{132,16},{156,16},{218,78},{218,102},{156,164},{132,164},{70,102},{70,78}};
    Pen edge(Color(85,key.GetR(),key.GetG(),key.GetB()),1.5f);
    g.DrawPolygon(&edge,bezel,8);
    Point a[]={{102,37},{131,8},{157,8},{186,37}};
    g.DrawLines(&accent,a,4);
    SolidBrush chip(key);
    Point marker[]={{137,17},{151,17},{144,24}};g.FillPolygon(&chip,marker,3);
    auto saved=g.Save();
    g.TranslateTransform(89.f,35.f);g.ScaleTransform(1.10f,1.10f);if(s.id<25)glyph(g,s.tool,s.id);
    g.Restore(saved);
    FontFamily family(L"Segoe UI");
    StringFormat center;
    center.SetAlignment(StringAlignmentCenter);center.SetLineAlignment(StringAlignmentCenter);
    center.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
    const wchar_t* name=caption(s);
    GraphicsPath outline;
    RectF bounds{};
    for(int px=29;px>=20;--px){
        outline.Reset();
        outline.AddString(name,-1,&family,FontStyleBold,float(px),PointF(144.f,199.f),&center);
        outline.GetBounds(&bounds);
        if(bounds.Width<=244.f)break;
    }
    int w=std::min(138,std::max(79,15+int(std::ceil(bounds.Width*.5f))));
    Point plate[]={{144-w,179},{144+w,179},{144+w-8,219},{144-w+8,219}};
    SolidBrush nameBg(Color(218,6,16,24)),white(Color(255,248,248,241));
    g.FillPolygon(&nameBg,plate,4);g.DrawLine(&hair,144-w,179,144+w,179);
    g.DrawLine(&accent,122,219,166,219);g.FillPath(&white,&outline);
}
static bool make(){
    constexpr int width=tw*columns,height=th*rows;
    Bitmap art(width,height,PixelFormat32bppARGB);
    {
        Graphics g(&art);g.Clear(Color(0,0,0,0));
        g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetPixelOffsetMode(PixelOffsetModeHalf);
        for(unsigned i=0;i<29;i++){
            g.ResetTransform();
            g.TranslateTransform(float((i%columns)*tw),float((i/columns)*th));
            tile(g,i<25?qs::stock[i]:qs::Item{true,i});
        }
    }
    // BGRA, straight alpha. Embed into the add-on as a read-only resource.
    Rect rect(0,0,width,height);BitmapData lock{};
    if(art.LockBits(&rect,ImageLockModeRead,PixelFormat32bppARGB,&lock)!=Ok)return false;
    FILE* out=nullptr;
    if(fopen_s(&out,english?"wheelEN.bgra":"wheelRU.bgra","wb"))return false;
    bool ok=true;
    for(int y=0;y<height;y++) {
        const auto* row=static_cast<BYTE*>(lock.Scan0)+ptrdiff_t(y)*lock.Stride;
        if(fwrite(row,4,width,out)!=width)ok=false;
    }
    if(fclose(out))ok=false;
    art.UnlockBits(&lock);
    return ok;
}
int main(){
    ULONG_PTR tok=0;GdiplusStartupInput input;
    if(GdiplusStartup(&tok,&input,nullptr)!=Ok)return 2;
    bool ok=make();
    english=true;
    ok=make() && ok;
    GdiplusShutdown(tok);return ok?0:3;
}
