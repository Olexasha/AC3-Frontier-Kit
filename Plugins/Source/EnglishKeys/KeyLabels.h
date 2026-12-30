#pragma once
#include <array>
#include <cstdint>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

namespace labels {
// ACIII uses DirectInput physical key offsets for both keyboard profiles.
// These are names for UI text, never keyboard events or text entry.
constexpr uint32_t useDeviceName=0xffffffffu;
struct Label {
    const wchar_t* text=nullptr;
    uint32_t localized=useDeviceName;
};
constexpr auto makeNames(){
    std::array<Label,256> result{};
    // The optional second field is the verified ButtonDisplayInfo ID in record 34.
    result[DIK_ESCAPE]={L"ESC",0x63a46};
    result[DIK_1]={L"1"};
    result[DIK_2]={L"2"};
    result[DIK_3]={L"3"};
    result[DIK_4]={L"4"};
    result[DIK_5]={L"5"};
    result[DIK_6]={L"6"};
    result[DIK_7]={L"7"};
    result[DIK_8]={L"8"};
    result[DIK_9]={L"9"};
    result[DIK_0]={L"0"};
    result[DIK_MINUS]={L"-"};
    result[DIK_EQUALS]={L"="};
    result[DIK_BACK]={L"BACKSPACE"};
    result[DIK_TAB]={L"TAB"};
    result[DIK_Q]={L"Q"};
    result[DIK_W]={L"W"};
    result[DIK_E]={L"E"};
    result[DIK_R]={L"R"};
    result[DIK_T]={L"T"};
    result[DIK_Y]={L"Y"};
    result[DIK_U]={L"U"};
    result[DIK_I]={L"I"};
    result[DIK_O]={L"O"};
    result[DIK_P]={L"P"};
    result[DIK_LBRACKET]={L"["};
    result[DIK_RBRACKET]={L"]"};
    result[DIK_RETURN]={L"ENTER"};
    result[DIK_LCONTROL]={L"L CTRL",0x63a2f};
    result[DIK_A]={L"A"};
    result[DIK_S]={L"S"};
    result[DIK_D]={L"D"};
    result[DIK_F]={L"F"};
    result[DIK_G]={L"G"};
    result[DIK_H]={L"H"};
    result[DIK_J]={L"J"};
    result[DIK_K]={L"K"};
    result[DIK_L]={L"L"};
    result[DIK_SEMICOLON]={L";"};
    result[DIK_APOSTROPHE]={L"'"};
    result[DIK_GRAVE]={L"`"};
    result[DIK_LSHIFT]={L"L SHIFT"};
    result[DIK_BACKSLASH]={L"\\"};
    result[DIK_Z]={L"Z"};
    result[DIK_X]={L"X"};
    result[DIK_C]={L"C"};
    result[DIK_V]={L"V"};
    result[DIK_B]={L"B"};
    result[DIK_N]={L"N"};
    result[DIK_M]={L"M"};
    result[DIK_COMMA]={L","};
    result[DIK_PERIOD]={L"."};
    result[DIK_SLASH]={L"/"};
    result[DIK_RSHIFT]={L"R SHIFT"};
    result[DIK_MULTIPLY]={L"NUM *",0x6df34};
    result[DIK_LMENU]={L"L ALT",0x63a2d};
    result[DIK_SPACE]={L"SPACE",0x63a2c};
    result[DIK_CAPITAL]={L"CAPS LOCK",0x63a26};
    result[DIK_F1]={L"F1"};
    result[DIK_F2]={L"F2"};
    result[DIK_F3]={L"F3"};
    result[DIK_F4]={L"F4"};
    result[DIK_F5]={L"F5"};
    result[DIK_F6]={L"F6"};
    result[DIK_F7]={L"F7"};
    result[DIK_F8]={L"F8"};
    result[DIK_F9]={L"F9"};
    result[DIK_F10]={L"F10"};
    result[DIK_NUMLOCK]={L"NUM LOCK",0x63a39};
    result[DIK_SCROLL]={L"SCROLL LOCK",0x63a38};
    result[DIK_NUMPAD7]={L"NUM 7",0x63a41};
    result[DIK_NUMPAD8]={L"NUM 8",0x63a42};
    result[DIK_NUMPAD9]={L"NUM 9",0x63a43};
    result[DIK_SUBTRACT]={L"NUM -",0x6df33};
    result[DIK_NUMPAD4]={L"NUM 4",0x63a3e};
    result[DIK_NUMPAD5]={L"NUM 5",0x63a3f};
    result[DIK_NUMPAD6]={L"NUM 6",0x63a40};
    result[DIK_ADD]={L"NUM +",0x6df32};
    result[DIK_NUMPAD1]={L"NUM 1",0x63a3b};
    result[DIK_NUMPAD2]={L"NUM 2",0x63a3c};
    result[DIK_NUMPAD3]={L"NUM 3",0x63a3d};
    result[DIK_NUMPAD0]={L"NUM 0",0x63a3a};
    result[DIK_DECIMAL]={L"NUM .",0x63a44};
    result[DIK_OEM_102]={L"\\"};
    result[DIK_F11]={L"F11"};
    result[DIK_F12]={L"F12"};
    result[DIK_F13]={L"F13"};
    result[DIK_F14]={L"F14"};
    result[DIK_F15]={L"F15"};
    result[DIK_KANA]={L"KANA"};
    result[DIK_ABNT_C1]={L"ABNT_C1"};
    result[DIK_CONVERT]={L"CONVERT"};
    result[DIK_NOCONVERT]={L"NO CONVERT"};
    result[DIK_YEN]={L"YEN"};
    result[DIK_ABNT_C2]={L"ABNT_C2"};
    result[DIK_NUMPADEQUALS]={L"NUM =",0x6df2f};
    result[DIK_PREVTRACK]={L"PREV TRACK"};
    result[DIK_AT]={L"@"};
    result[DIK_COLON]={L":"};
    result[DIK_UNDERLINE]={L"_"};
    result[DIK_KANJI]={L"KANJI"};
    result[DIK_STOP]={L"STOP"};
    result[DIK_AX]={L"AX"};
    result[DIK_NEXTTRACK]={L"NEXT TRACK"};
    result[DIK_NUMPADENTER]={L"NUM ENTER",0x63a45};
    result[DIK_RCONTROL]={L"R CTRL",0x63a29};
    result[DIK_MUTE]={L"MUTE"};
    result[DIK_CALCULATOR]={L"CALCULATOR"};
    result[DIK_PLAYPAUSE]={L"PLAY/PAUSE"};
    result[DIK_MEDIASTOP]={L"MEDIA STOP"};
    result[DIK_VOLUMEDOWN]={L"VOL DOWN"};
    result[DIK_VOLUMEUP]={L"VOL UP"};
    result[DIK_WEBHOME]={L"WEB HOME"};
    result[DIK_NUMPADCOMMA]={L"NUM ,",0x6df31};
    result[DIK_DIVIDE]={L"NUM /",0x6df29};
    result[DIK_SYSRQ]={L"PRINT SCREEN"};
    result[DIK_RMENU]={L"R ALT",0x63a2a};
    result[DIK_PAUSE]={L"PAUSE"};
    result[DIK_HOME]={L"HOME",0x63a33};
    result[DIK_UP]={L"UP",0x6df2b};
    result[DIK_PRIOR]={L"PAGE UP",0x63a35};
    result[DIK_LEFT]={L"LEFT",0x6df2a};
    result[DIK_RIGHT]={L"RIGHT",0x6df2c};
    result[DIK_END]={L"END",0x63a34};
    result[DIK_DOWN]={L"DOWN",0x6df2d};
    result[DIK_NEXT]={L"PAGE DOWN",0x63a36};
    result[DIK_INSERT]={L"INS",0x63a32};
    result[DIK_DELETE]={L"DEL",0x63a31};
    result[DIK_LWIN]={L"L WIN",0x63a2e};
    result[DIK_RWIN]={L"R WIN",0x63a2b};
    result[DIK_APPS]={L"MENU"};
    result[DIK_POWER]={L"POWER"};
    result[DIK_SLEEP]={L"SLEEP"};
    result[DIK_WAKE]={L"WAKE"};
    result[DIK_WEBSEARCH]={L"WEB SEARCH"};
    result[DIK_WEBFAVORITES]={L"WEB FAVORITES"};
    result[DIK_WEBREFRESH]={L"WEB REFRESH"};
    result[DIK_WEBSTOP]={L"WEB STOP"};
    result[DIK_WEBFORWARD]={L"WEB FORWARD"};
    result[DIK_WEBBACK]={L"WEB BACK"};
    result[DIK_MYCOMPUTER]={L"MY COMPUTER"};
    result[DIK_MAIL]={L"MAIL"};
    result[DIK_MEDIASELECT]={L"MEDIA SELECT"};
    return result;
}
inline constexpr auto names=makeNames();
constexpr const wchar_t* lookup(unsigned type,unsigned code){
    return type==1 && code<names.size()?names[code].text:nullptr;
}
struct DisplayInfo {uint32_t loc;uint8_t icon;uint8_t padding[3];};
static_assert(sizeof(DisplayInfo)==8);
constexpr unsigned overrideCount(){
    unsigned count=0;
    for(const auto& item:names)if(item.localized!=useDeviceName)++count;
    return count;
}
static_assert(overrideCount()==39 && names[DIK_SPACE].localized==0x63a2c);
static_assert(names[DIK_E].text[0]==L'E' && names[DIK_R].text[0]==L'R');
}
