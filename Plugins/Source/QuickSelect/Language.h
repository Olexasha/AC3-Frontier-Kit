#pragma once
namespace qhud {
inline unsigned resourceID(const wchar_t* setting,LANGID system){
    if(!_wcsicmp(setting,L"RU"))return 101;
    if(!_wcsicmp(setting,L"EN"))return 102;
    return PRIMARYLANGID(system)==LANG_RUSSIAN ? 101 : 102;
}
}
