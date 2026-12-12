#pragma once
#include "artwork.hpp"

class BaseCursor {
    HCURSOR original{};
    static constexpr auto marker=L"TemporaryArrow";
    static bool mark() {
        DWORD value=1;
        return RegSetKeyValueW(HKEY_CURRENT_USER,Preferences::key,marker,REG_DWORD,&value,sizeof(value))==ERROR_SUCCESS;
    }
    static void unmark() { RegDeleteKeyValueW(HKEY_CURRENT_USER,Preferences::key,marker); }
public:
    HCURSOR system() const { return original ? original : LoadCursorW(nullptr,IDC_ARROW); }
    bool recover() {
        DWORD value{}, bytes=sizeof(value);
        if (RegGetValueW(HKEY_CURRENT_USER,Preferences::key,marker,RRF_RT_REG_DWORD,nullptr,&value,&bytes) || !value)
            return true;
        if (!SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0)) return false;
        unmark();
        return true;
    }
    bool apply(const Preferences& p,int size) {
        if (p.normal==System) {
            if (!original) return true;
            if (!SetSystemCursor(original,32512)) return false;
            original=nullptr;
            unmark();
            return true;
        }
        HCURSOR cur{};
        if (p.normal==Custom) cur=loadCustomCursor(p,size);
        else if (auto f=arrowFrame(p.normal,p)) cur=cursorFrom(*f,size);
        if (!cur) return false;
        HCURSOR backup{};
        if (!original) {
            backup=(HCURSOR)CopyIcon(system());
            if (!backup || !mark()) {
                DestroyCursor(backup); DestroyCursor(cur); return false;
            }
        }
        if (!SetSystemCursor(cur,32512)) {
            DestroyCursor(cur); DestroyCursor(backup);
            if (!original) unmark();
            return false;
        }
        if (backup) original=backup;
        return true;
    }
    ~BaseCursor() {
        if (original && !apply(Preferences{},0)) {
            DestroyCursor(original);
            recover();
        }
    }
};
