#pragma once
#include "preferences.hpp"
#include <lunasvg.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <vector>
#include <cmath>
#include <cstdio>

struct Source { int family, role; double hotX, hotY; int delay; const char* svg; };
static const Source sources[] = {
#include "shapes.inc"
};
struct Frame {
    double hotX, hotY;
    int delay;
    std::unique_ptr<lunasvg::Document> doc;
};
inline std::string hexColor(COLORREF color) {
    char hex[8];
    std::snprintf(hex,sizeof(hex),"#%02X%02X%02X",GetRValue(color),GetGValue(color),GetBValue(color));
    return hex;
}
inline void replaceColor(std::string& text,const char* old,const std::string& value) {
    for (size_t pos=0; (pos=text.find(old,pos))!=std::string::npos; pos+=value.size())
        text.replace(pos,7,value);
}
inline std::string colors(const char* source,int theme,COLORREF color) {
    std::string svg(source);
    if (theme == Mac || theme == MacLight || (theme >= WinWhite && theme <= WinColor)) {
        COLORREF fill = theme == WinColor ? color : (theme == Mac || theme == WinBlack ? 0 : RGB(255,255,255));
        bool light = 299*GetRValue(fill)+587*GetGValue(fill)+114*GetBValue(fill)>145000;
        // Replace palette markers in two passes, allowing pure blue and green as user colors.
        replaceColor(svg,"#00FF00","@fill@@");
        replaceColor(svg,"#0000FF",light ? "#000000" : "#FFFFFF");
        replaceColor(svg,"@fill@@",hexColor(fill));
    }
    return svg;
}
inline int familyOf(int theme) {
    if (theme == MacLight) return Mac;
    if (theme == WinBlack || theme == WinColor) return WinWhite;
    return theme;
}
inline HCURSOR loadCustomCursor(const Preferences& p,int size=0) {
    return (HCURSOR)LoadImageW(nullptr,p.cur,IMAGE_CURSOR,size,size,LR_LOADFROMFILE);
}
inline std::unique_ptr<Frame> arrowFrame(int theme,const Preferences& p) {
    if (theme == Custom) {
        std::ifstream file(std::filesystem::path(p.svg), std::ios::binary|std::ios::ate);
        if (!file || file.tellg()<=0 || file.tellg()>4*1024*1024) return {};
        std::string svg(size_t(file.tellg()),' ');
        file.seekg(0);
        if (!file.read(svg.data(),svg.size())) return {};
        auto doc=lunasvg::Document::loadFromData(svg);
        if (!doc || !(doc->width()>0 && doc->width()<=65536 && doc->height()==doc->width())) return {};
        HCURSOR cur=loadCustomCursor(p);
        ICONINFO info{};
        if (!cur) return {};
        bool ok=GetIconInfo(cur,&info);
        DestroyCursor(cur);
        if (!ok) return {};
        BITMAP bm{};
        GetObjectW(info.hbmColor ? info.hbmColor : info.hbmMask,sizeof(bm),&bm);
        if (!info.hbmColor) bm.bmHeight/=2;
        DeleteObject(info.hbmColor); DeleteObject(info.hbmMask);
        if (bm.bmWidth<=0 || bm.bmHeight<=0) return {};
        return std::make_unique<Frame>(Frame{info.xHotspot*doc->width()/bm.bmWidth,
                   info.yHotspot*doc->height()/bm.bmHeight,0,std::move(doc)});
    }
    for (const auto& s:sources) if (s.role==32512 && s.family==familyOf(theme)) {
        auto doc=lunasvg::Document::loadFromData(colors(s.svg,theme,p.color));
        if (doc) return std::make_unique<Frame>(Frame{s.hotX,s.hotY,0,std::move(doc)});
    }
    return {};
}
inline HCURSOR cursorFrom(const Frame& f,int size) {
    auto b=f.doc->renderToBitmap(size,size);
    if (!b.data()) return nullptr;
    BITMAPINFO bi{};
    bi.bmiHeader={sizeof(BITMAPINFOHEADER),size,-size,1,32,BI_RGB};
    void* pixels{};
    HBITMAP color=CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    if (!color) return nullptr;
    memcpy(pixels,b.data(),size_t(size)*size*4);
    std::vector<BYTE> blank(size_t((size+15)/16)*2*size,0);
    HBITMAP mask=CreateBitmap(size,size,1,1,blank.data());
    ICONINFO info{FALSE,DWORD(std::lround(size*f.hotX/f.doc->width())),
        DWORD(std::lround(size*f.hotY/f.doc->height())),mask,color};
    HCURSOR cur=mask ? (HCURSOR)CreateIconIndirect(&info) : nullptr;
    DeleteObject(color); DeleteObject(mask);
    return cur;
}
class Artwork {
    struct Shape {
        HCURSOR cursor{};
        int duration{}, family{};
        std::vector<Frame> frames;
        const Frame& at(ULONGLONG now) const {
            int t=duration ? int(now%duration) : 0;
            for (const auto& f:frames) if ((t-=f.delay)<0) return f;
            return frames.front();
        }
    };
    std::map<int,Shape> shapes;
public:
    bool load(const Preferences& p) {
        int theme=p.effectTheme(), family=familyOf(theme);
        for (const auto& s:sources) {
            if (s.family!=Breeze && s.family!=family) continue;
            auto& shape=shapes[s.role];
            if (shape.family!=s.family) { shape=Shape{}; shape.family=s.family; }
            auto doc=lunasvg::Document::loadFromData(colors(s.svg,s.family==family ? theme : Breeze,p.color));
            if (!doc || doc->width()<=0 || doc->height()<=0) return false;
            shape.frames.push_back({s.hotX,s.hotY,s.delay,std::move(doc)});
            shape.duration+=s.delay;
        }
        if (theme==Custom) {
            auto custom=arrowFrame(Custom,p);
            if (!custom) return false;
            Shape& arrow=shapes[32512];
            arrow.frames.clear(); arrow.duration=0;
            arrow.frames.push_back(std::move(*custom));
        }
        for (auto& [role,shape]:shapes) shape.cursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(role));
        return !shapes.empty();
    }
    const Frame& select(HCURSOR cursor,ULONGLONG now) const {
        for (const auto& [role,shape]:shapes)
            if (cursor && shape.cursor==cursor) return shape.at(now);
        return shapes.at(32512).frames.front();
    }
};
