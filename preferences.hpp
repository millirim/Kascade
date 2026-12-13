#pragma once
#include <windows.h>
#include <algorithm>
#include <string>

enum Theme { System, Breeze, BreezeLight, Adwaita, Mac, MacLight, WinWhite, WinBlack, WinColor, Custom, ThemeCount };
inline constexpr const wchar_t* themeNames[] = {
    L"Текущая стрелка Windows", L"KDE · Breeze", L"KDE · Breeze Light", L"GNOME · Adwaita",
    L"macOS · тёмная", L"macOS · светлая", L"Windows · белая", L"Windows · чёрная",
    L"Windows · свой цвет", L"Своя пара CUR + SVG"
};
struct Preferences {
    DWORD version = 3;
    int normal = System, zoom = System, limitTenths = 120, delay = 2000;
    COLORREF color = RGB(45,185,244);
    wchar_t cur[MAX_PATH]{}, svg[MAX_PATH]{};
    int english = 0, mode = 0, style = 0;
    int dynamic = 0, updates = 1;
    double maximum() const { return limitTenths/10.; }
    int effectTheme() const {
        if (zoom || normal) return zoom ? zoom : normal;
        wchar_t filename[MAX_PATH]{};
        DWORD bytes=sizeof(filename);
        if (RegGetValueW(HKEY_CURRENT_USER,L"Control Panel\\Cursors",L"Arrow",
                         RRF_RT_REG_SZ,nullptr,filename,&bytes)!=ERROR_SUCCESS) return Breeze;
        std::wstring path(filename);
        auto slash=path.find_last_of(L"\\/");
        auto name=path.substr(slash==std::wstring::npos?0:slash+1);
        if (name.empty() || _wcsnicmp(name.c_str(),L"aero_arrow",10)==0) return WinWhite;
        return Breeze;
    }
    bool usesCustom() const { return normal == Custom || zoom == Custom; }
    static constexpr auto key = L"Software\\BreezeShake";
    bool save() const {
        return RegSetKeyValueW(HKEY_CURRENT_USER,key,L"Preferences",REG_BINARY,this,sizeof(*this)) == ERROR_SUCCESS;
    }
    static Preferences load() {
        Preferences p;
        DWORD bytes = sizeof(p);
        if (RegGetValueW(HKEY_CURRENT_USER,key,L"Preferences",RRF_RT_REG_BINARY,nullptr,&p,&bytes) ||
            !((bytes == offsetof(Preferences, english) && p.version == 1) ||
              (bytes == offsetof(Preferences, dynamic) && p.version == 2) ||
              (bytes == sizeof(p) && p.version == 3)) || p.normal < 0 || p.normal >= ThemeCount ||
            p.english < 0 || p.english > 1 || p.mode < 0 || p.mode > 2 || p.style < 0 || p.style > 8 ||
            p.zoom < 0 || p.zoom >= ThemeCount || p.delay < 200 || p.delay > 2000 ||
            p.updates<0 || p.updates>2 || p.dynamic<0 || p.dynamic>1) return {};
        if (p.version<3) {
            if (p.limitTenths<2 || p.limitTenths>6) return {};
            p.limitTenths=p.limitTenths==6 ? 120 : p.limitTenths*10;
            if (p.delay==250) p.delay=2000;
            p.version=3;
        }
        if (p.limitTenths<15 || p.limitTenths>320) return {};
        p.cur[MAX_PATH-1] = p.svg[MAX_PATH-1] = 0;
        return p;
    }
};
