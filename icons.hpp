#pragma once
#include <windows.h>
#include <QtWidgets/QtWidgets>

inline bool darkTheme(const wchar_t* value, DWORD defaultLight) {
    DWORD light, bytes=sizeof(light);
    if (RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     value,RRF_RT_REG_DWORD,nullptr,&light,&bytes)!=ERROR_SUCCESS)
        light=defaultLight;
    return !light;
}

// Keep both polarities in memory so changing themes needs no rasterization.
class ThemeIcons {
    QIcon original, inverse;
public:
    explicit ThemeIcons(int id) {
        for (int n:{16,20,24,32,40,48,64,128,256}) {
            auto handle=(HICON)LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(id),IMAGE_ICON,n,n,0);
            if (!handle) continue;
            QImage image=QImage::fromHICON(handle).convertToFormat(QImage::Format_ARGB32);
            DestroyIcon(handle);
            original.addPixmap(QPixmap::fromImage(image));
            image.invertPixels(QImage::InvertRgb);
            inverse.addPixmap(QPixmap::fromImage(image));
        }
    }
    const QIcon& forBackground(bool dark) const { return dark ? inverse : original; }

    void updateTray(QSystemTrayIcon& tray,bool dark) const {
        const auto& next=forBackground(dark);
        if (tray.icon().cacheKey()!=next.cacheKey()) tray.setIcon(next);
    }
};

