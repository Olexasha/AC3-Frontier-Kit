#pragma once
#include <gdiplus.h>

// Original monochrome inventory marks. Coordinates are in a 100-unit square.
// The caller owns the background, opacity, transform and antialiasing.
namespace qs_glyph_detail {
using Gdiplus::Graphics;
using Gdiplus::GraphicsPath;
using Gdiplus::Color;
using Gdiplus::SolidBrush;
using Gdiplus::Pen;
using Gdiplus::ARGB;
constexpr ARGB bone=0xfffff9e9u, blue=0xffa4c7ccu, ink=0xff1a343fu;

class Mark {
    Graphics& canvas;
    static float coord(const char*& p) {
        while (*p==' ') ++p;
        unsigned n=0;
        while (*p>='0' && *p<='9') n=n*10u+unsigned(*p++-'0');
        return static_cast<float>(n);
    }
    // A contour starts with x y. Subsequent pairs are straight segments;
    // C adds a cubic curve and M begins a separate contour.
    static void trace(GraphicsPath& path,const char* s) {
        float x=coord(s),y=coord(s);
        while (*s) {
            if (*s==' ') {++s;continue;}
            if (*s=='M') {
                ++s;path.StartFigure();x=coord(s);y=coord(s);continue;
            }
            if (*s=='C') {
                ++s;
                const float a=coord(s),b=coord(s),c=coord(s),d=coord(s);
                const float u=coord(s),v=coord(s);
                path.AddBezier(x,y,a,b,c,d,u,v);x=u;y=v;continue;
            }
            if (*s<'0' || *s>'9') return;
            const float u=coord(s),v=coord(s);
            path.AddLine(x,y,u,v);x=u;y=v;
        }
    }
    void fill(const char* s,ARGB color=bone) {
        GraphicsPath p;trace(p,s);p.CloseFigure();
        SolidBrush b{Color(color)};canvas.FillPath(&b,&p);
    }
    void line(const char* s,float width=4.f,ARGB color=bone) {
        GraphicsPath p;trace(p,s);
        Pen pen{Color(color),width};
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
        canvas.DrawPath(&pen,&p);
    }
    void oval(float x,float y,float a,float b,ARGB color=bone) {
        SolidBrush brush{Color(color)};canvas.FillEllipse(&brush,x-a,y-b,2.f*a,2.f*b);
    }
    void band(float x,float y,float a,float b,float w,ARGB color=bone) {
        Pen pen{Color(color),w};canvas.DrawEllipse(&pen,x-a,y-b,2.f*a,2.f*b);
    }
    void wrap() {
        line("14 75 24 83 M20 69 30 77 M26 63 36 71",3.f,ink);
    }
public:
    explicit Mark(Graphics& graphics):canvas(graphics) {}
    void melee(unsigned id) {
        switch(id) {
        case 0: // Folded fingers and thumb over the palm.
            fill("21 41 74 31 84 46 72 69 69 79 32 79 26 67 15 57 13 40");
            fill("13 46 12 30 C12 21 24 18 29 24 C30 12 44 12 47 20 C49 8 64 11 65 21 C69 14 82 18 82 27 82 39 64 44 55 54 22 55");
            fill("33 73 69 71 68 80 32 79",blue);
            fill("32 82 69 82 69 89 32 89");
            line("29 21 31 49 M47 17 49 43 M65 17 66 36 M14 48 C22 57 36 53 43 50",4.f,ink);
            line("84 38 75 29 48 35 C37 38 38 49 47 52 59 51 C52 55 51 61 51 64",5.f,ink);
            fill("82 35 87 43 78 57 67 50 74 43");break;
        case 1: // Paired sliding blades and bracer.
            fill("15 60 17 42 32 53 46 70 56 85 34 92 14 75");
            fill("15 61 36 82 45 79 52 85 34 92 14 75",blue);
            line("18 49 49 82 M16 64 35 84",3.f,ink);
            fill("20 43 50 13 68 5 61 23 32 54");
            fill("30 49 68 5 61 23 32 54",blue);
            fill("38 61 75 24 94 16 87 36 51 74");
            fill("47 67 94 16 87 36 51 74",blue);
            line("17 41 55 79",5.f,ink);
            line("19 42 55 77",3.f,bone);
            oval(31,67,4,4,ink);break;
        case 2: // Curved sabre with knuckle bow.
            fill("30 57 C55 47 75 28 88 6 C91 32 70 56 40 70");
            fill("36 63 C64 49 80 32 88 6 C91 32 70 56 40 70",blue);
            line("36 63 C59 52 73 40 81 27",2.5f,ink);
            line("13 83 34 62",10.f);line("13 83 34 62",3.f,blue);
            line("21 49 47 76 M42 71 C47 91 23 93 13 84",5.f);
            oval(13,83,6,6);oval(22,50,4,4,blue);break;
        case 3: // Broad, bearded two-handed axe.
            fill("7 83 67 20 73 26 16 92 9 91");
            line("14 87 65 31",3.f,blue);
            line("16 76 24 83 M22 70 30 77 M28 64 36 71",3.f,ink);
            fill("31 12 42 7 61 22 70 14 79 23 74 33 94 45 C89 61 78 72 62 77 63 55 52 40 36 31");
            fill("93 45 C88 61 78 72 62 77 64 70 63 65 62 61 C77 59 86 53 93 45",blue);
            line("39 14 61 32 70 23 M62 63 C72 60 83 54 88 49",3.f,ink);
            oval(62,34,4,4,ink);break;
        case 4: // Belt tomahawk.
            fill("15 79 62 16 71 22 26 89 14 91");
            line("23 81 64 24",3.f,blue);
            fill("18 12 43 14 66 23 88 34 83 45 58 34 38 36 25 46 C17 34 15 22 18 12");
            fill("18 12 28 13 C26 22 28 31 33 40 25 46 C17 34 15 22 18 12",blue);
            line("28 15 C26 23 29 33 33 38 M52 19 43 33 M60 23 52 32",3.f,ink);
            line("26 67 35 74 M22 73 31 80",3.f,ink);
            line("34 63 C55 51 47 75 64 64",3.f,blue);
            fill("58 64 77 57 71 67 60 72");break;
        case 7: // Musket.
            fill("6 72 29 62 39 52 45 56 12 91");
            fill("8 78 37 60 42 57 12 91",blue);
            line("36 60 85 12",8.f);
            line("42 63 79 26",4.f,blue);
            line("33 55 28 48 35 46 M86 18 81 13",4.f);
            line("37 63 C47 71 53 64 49 57",3.f);
            line("62 30 68 36 M70 22 76 28 M14 73 20 83",3.f,ink);break;
        case 8: // War club with a faceted stone head.
            fill("12 78 C33 62 47 47 56 27 68 40 C50 59 41 72 23 91 14 91");
            fill("17 88 60 41 63 47 23 91 14 91",blue);
            fill("44 16 58 8 76 12 89 25 90 40 78 51 58 45 44 33");
            fill("44 16 55 28 76 34 89 25 90 40 78 51 58 45 44 33",blue);
            line("46 20 59 32 77 37 87 29 M59 32 61 13 M77 37 77 46 M46 41 56 50",3.5f,ink);
            line("19 74 29 83 M25 68 35 77 M31 62 41 71",3.f,ink);break;
        case 9: // Dagger.
            fill("32 53 62 22 90 9 78 38 47 68");
            fill("39 60 90 9 78 38 47 68",blue);
            line("41 59 74 26",3.f,ink);
            line("16 82 39 60",13.f);wrap();
            line("22 44 55 77",6.f);
            oval(14,84,7,7);oval(14,84,3,3,ink);break;
        default: unknown();break;
        }
    }
    void unknown() {
        band(50,50,30,30,5);oval(50,50,10,10,blue);
    }
    void pistol() {
        fill("8 78 C14 62 12 50 30 45 45 42 79 21 86 31 44 58 32 59 C24 59 28 75 20 85");
        fill("10 76 23 79 20 86 9 81",blue);
        line("41 41 82 16",6.f);
        line("46 43 85 19",3.f,ink);
        line("85 27 79 17 M23 49 19 39 28 33 32 38 M35 45 37 35",5.f);
        line("31 57 C29 77 57 65 48 53 M38 55 42 62",4.f,blue);
        line("59 34 66 44 M66 30 73 40",3.f,ink);
        oval(30,52,3,3,ink);
    }
    void tool(unsigned id) {
        switch(id) {
        case 1:pistol();break;
        case 2:{
            const auto saved=canvas.Save();
            canvas.TranslateTransform(100,0);canvas.ScaleTransform(-1,1);
            pistol();canvas.Restore(saved);break;
        }
        case 3: // Longbow and nocked arrow.
            line("10 18 23 76 82 89",3.f,blue);
            line("10 18 C24 25 37 9 61 38 C91 61 73 76 82 89",6.f);
            line("16 83 78 21",4.f);
            fill("66 22 92 8 79 35 76 24");
            fill("9 92 9 78 26 61 25 73 37 73 21 89");
            line("52 33 66 47",9.f,blue);line("52 33 66 47",3.f,ink);break;
        case 4: // Rope dart.
            line("56 46 C40 68 23 29 13 54 C3 79 41 100 59 79 C76 57 45 44 32 59 C18 75 51 84 47 67",5.f,blue);
            fill("50 37 62 21 91 8 78 38 62 49");
            fill("56 42 91 8 78 38 62 49",blue);
            line("47 36 62 51",5.f);
            fill("53 43 28 37 18 17 42 26");break;
        case 5: // Rising smoke.
            fill("35 43 65 43 65 52 C88 65 77 91 50 91 C24 91 12 65 35 52");
            fill("26 67 C37 83 62 84 76 64 C79 98 22 100 26 67",blue);
            line("32 53 68 53 M29 64 72 64",3.f,ink);
            line("46 39 C20 32 38 9 50 18 C43 20 47 27 52 25 C67 21 46 7 67 8 C85 8 90 28 71 31",5.f);
            oval(21,27,5,5,blue);break;
        case 6: // Two fletched darts.
            line("14 71 65 19 M38 85 84 39",5.f);
            fill("53 18 76 8 66 31 62 22");
            fill("71 38 94 27 84 51 81 41");
            fill("9 77 10 59 27 43 26 59 41 59 24 76",blue);
            fill("31 91 32 74 48 58 47 74 62 74 46 90",blue);
            line("15 70 28 57 M36 85 49 72",3.f,ink);break;
        case 8: // Trip mine and trigger.
            fill("11 53 89 53 89 72 C84 94 16 94 11 72",blue);
            oval(50,53,40,19);band(50,53,33,13,3,ink);
            line("17 68 C36 79 62 79 83 68",3.f,ink);
            oval(50,51,13,7,ink);
            line("49 51 60 20 83 12",5.f);
            line("48 48 53 36",3.f,ink);
            band(60,22,10,10,4);
            line("24 49 33 29 46 33",4.f);break;
        case 9: // Open jaw trap.
            fill("8 30 19 35 18 48 28 44 28 57 41 53 39 69 48 75 38 82 20 70 9 52");
            fill("92 30 81 35 82 48 72 44 72 57 59 53 61 69 52 75 62 82 80 70 91 52");
            line("23 75 76 75 M50 74 50 47",5.f,blue);
            oval(50,46,16,6,blue);
            oval(50,76,11,11);oval(50,76,5,5,ink);
            line("44 32 37 21 M50 28 50 13 M57 32 64 21",3.f);break;
        case 10: // Bait.
            line("18 82 42 57",10.f,blue);oval(13,77,7,7);oval(23,87,7,7);
            fill("27 53 C20 23 58 2 80 20 C104 40 77 78 46 73 34 69");
            fill("32 62 C57 76 87 49 86 29 C97 52 68 79 46 73 34 69",blue);
            line("40 53 C22 28 67 7 76 34 C83 55 59 65 54 53",4.f,ink);
            oval(56,37,8,7,ink);break;
        case 11: // Salt pouch.
            fill("28 11 48 17 69 11 60 34 C93 64 87 88 60 88 36 88 C5 88 15 57 39 34");
            line("33 30 65 30 M34 36 63 36",4.f,ink);
            fill("34 63 48 47 65 63 49 79",blue);
            line("39 63 59 63 M49 53 49 72",3.f,ink);break;
        case 12: // Horse call.
            fill("19 85 C24 66 48 58 45 46 32 54 13 60 9 45 31 24 36 9 43 19 55 8 54 18 C74 19 83 36 91 49 76 43 92 64 75 60 83 76 66 69 73 87");
            fill("56 24 C83 38 59 65 72 87 47 85 C70 60 70 36 56 24",blue);
            line("43 47 C54 43 55 38 55 34 M18 40 26 51",3.f,ink);
            oval(37,32,3,3,ink);oval(16,47,2,2,ink);break;
        case 13: // Coins.
            fill("9 34 62 34 62 76 C57 92 14 92 9 76",blue);
            oval(35,34,27,12);band(35,34,19,7,3,ink);
            line("9 44 C20 53 51 53 61 44 M9 56 C20 65 51 65 61 56 M9 68 C20 77 51 77 61 68",4.f,ink);
            oval(68,63,26,28,ink);oval(68,63,23,25);band(68,63,17,19,3,ink);
            fill("68 49 77 63 68 77 59 63",ink);break;
        case 14: // Orb.
            band(50,50,34,34,5);
            band(50,50,15,34,4,blue);band(50,50,34,13,4);oval(50,50,7,7);break;
        case 17: // Wolf.
            fill("12 11 35 29 50 23 65 29 88 11 78 50 89 67 68 62 56 89 44 89 32 62 11 67 22 50");
            fill("18 22 33 35 27 46 M82 22 67 35 73 46",blue);
            fill("25 45 41 51 43 58 31 55 M75 45 59 51 57 58 69 55 M41 72 59 72 50 83",ink);break;
        case 18: // Eagle.
            fill("9 71 28 46 16 49 C30 17 58 9 74 30 88 37 91 56 74 47 53 56 49 82 44 68 21 85 28 68");
            fill("74 30 88 37 91 56 74 47 60 49",blue);
            fill("43 31 68 35 59 41 51 39",ink);break;
        case 19: // Bear.
            oval(22,28,14,14);oval(78,28,14,14);oval(50,52,35,34);
            oval(50,67,20,17,blue);oval(35,46,4,4,ink);oval(65,46,4,4,ink);
            oval(50,63,10,7,ink);line("50 65 50 75",4.f,ink);break;
        default: unknown();break;
        }
    }
};
}
inline void glyph(Gdiplus::Graphics& g,bool tool,unsigned id) {
    qs_glyph_detail::Mark mark(g);
    if(tool)mark.tool(id);else mark.melee(id);
}
