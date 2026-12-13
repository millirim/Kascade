#include <windows.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <magnification.h>
#include <lunasvg.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <vector>
#include "gesture.hpp"
#include "kde_gesture.hpp"
#include "animation.hpp"
#include "timing.hpp"

#include "settings.hpp"
#include "updater.hpp"
#include <future>
#include <thread>
#include <utility>
class Overlay {
    HDC memory = CreateCompatibleDC(nullptr);
    HBITMAP bitmap{};
    HGDIOBJ previous{};
    void* pixels{};
    int capacity{}, size{};
    POINT lastOrigin{};
    const Frame* rendered{};
    bool hiddenCursor = false, visible = false;
    bool allocate(int n) {
        if (bitmap && n <= capacity) return true;
        if (bitmap) { SelectObject(memory, previous); DeleteObject(bitmap); }
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        capacity = ((n + 63) / 64) * 64;
        info.bmiHeader.biWidth = capacity;
        info.bmiHeader.biHeight = -capacity;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
        rendered = nullptr;
        if (!bitmap) return false;
        previous = SelectObject(memory, bitmap);
        return true;
    }
public:
    HWND window{};
    void invalidate() { rendered=nullptr; }
    ~Overlay() {
        hide();
        if (bitmap) { SelectObject(memory, previous); DeleteObject(bitmap); }
        if (memory) DeleteDC(memory);
    }
    bool draw(const Frame& frame, POINT mouse, int n) {
        if (!memory || !allocate(n)) return false;
        bool changed = rendered != &frame || size != n;
        if (changed) {
            lunasvg::Bitmap target(static_cast<uint8_t*>(pixels), n, n, capacity*4);
            target.clear(0);
            frame.doc->render(target, lunasvg::Matrix::scaled(n/frame.doc->width(), n/frame.doc->height()));
            rendered = &frame;
            size = n;
        }
        POINT origin{mouse.x - LONG(std::lround(n*frame.hotX/frame.doc->width())),
                     mouse.y - LONG(std::lround(n*frame.hotY/frame.doc->height()))};
        if (changed || !visible) {
            SIZE extent{n,n};
            POINT zero{};
            BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            if (!UpdateLayeredWindow(window, nullptr, &origin, &extent, memory,
                                     &zero, 0, &blend, ULW_ALPHA)) return false;
        }
        if (!visible || (!changed && (origin.x != lastOrigin.x || origin.y != lastOrigin.y))) {
            if (!SetWindowPos(window, HWND_TOPMOST, origin.x, origin.y, 0, 0,
                              SWP_NOACTIVATE | SWP_NOSIZE | SWP_SHOWWINDOW)) return false;
        }
        lastOrigin = origin;
        visible = true;
        if (!hiddenCursor) hiddenCursor = MagShowSystemCursor(FALSE) != FALSE;
        return hiddenCursor;
    }
    void hide() {
        if (hiddenCursor && MagShowSystemCursor(TRUE)) hiddenCursor = false;
        if (visible) ShowWindow(window, SW_HIDE);
        visible = false;
    }
};

constexpr UINT showSettings=WM_APP+2, applySettings=WM_APP+3, preview=WM_APP+4, pauseEffect=WM_APP+5;
struct Update {
    Preferences prefs;
    Artwork art;
    bool replaceArt{};
    bool persist=true;
};
#ifdef KASCADE_PROFILE
std::vector<double> frameTimes;
#endif

// Keep the window identifier and singleton shared with earlier builds.
constexpr wchar_t className[] = L"KDE.BreezeShake.Window.1";
class App {
    Artwork art;
    Overlay overlay;
    Gesture gesture;
    KdeGesture kde;
    Preferences prefs;
    BaseCursor baseCursor;
    bool paused{};
    HWND host{};
    std::map<HMONITOR,double> rates;
    void readRates() {
        rates.clear();
        EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR m,HDC,LPRECT,LPARAM data)->BOOL{
            reinterpret_cast<App*>(data)->rates[m]=refreshRate(m);
            return TRUE;
        },reinterpret_cast<LPARAM>(this));
    }
    HMONITOR monitor{};
    UINT dpi = 96;
    DWORD base = 32;
    ShakeAnimation animation;
    FrameClock clock;
    bool magnification{};

    void readSize() {
        DWORD value = 32, bytes = sizeof(value);
        RegGetValueW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", L"CursorBaseSize",
                     RRF_RT_REG_DWORD, nullptr, &value, &bytes);
        base = std::clamp<DWORD>(value, 16, 256);
    }
    void updateDpi(POINT p) {
        auto current = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
        if (current == monitor) return;
        monitor = current;
        clock.setRate(rates.count(current) ? rates.at(current) : 60.);
        UINT x = 96, y = 96;
        dpi = SUCCEEDED(GetDpiForMonitor(current, MDT_EFFECTIVE_DPI, &x, &y)) ? x : 96;
    }
    void reset() {
        overlay.hide();
        gesture = Gesture{};
        kde = KdeGesture{};
        animation = ShakeAnimation{};
        animation.setHold(prefs.delay);
        clock.stop();
    }
    int configure(Update& update) {
        const auto& requested=update.prefs;
        int size=std::clamp(MulDiv(int(base),GetDpiForSystem(),96),16,256);
        bool changeBase=requested.normal!=prefs.normal ||
            (requested.normal==WinColor && requested.color!=prefs.color) ||
            (requested.normal==Custom && wcscmp(requested.cur,prefs.cur)!=0);
        if (changeBase && !baseCursor.apply(requested,size)) return 1;
        if (update.persist && !requested.save()) {
            if (changeBase) baseCursor.apply(prefs,size);
            return 2;
        }
        if (update.replaceArt) {
            overlay.invalidate();
            std::swap(art,update.art);
        }
        if (prefs.dynamic!=requested.dynamic || prefs.limitTenths!=requested.limitTenths ||
            prefs.delay!=requested.delay) reset();
        prefs=requested;
        animation.setHold(prefs.delay);
        return 0;
    }
    void activate(double now, double scale) {
        if (scale==0) animation.kdeShake(now,prefs.maximum());
        else animation.shake(now, std::min(scale,prefs.maximum()));
        if (!clock.armed() && !clock.next()) reset();
    }
    void sample(const CURSORINFO& ci, double now) {
        if (paused) return;
        updateDpi(ci.ptScreenPos);
        if ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON) |
             GetAsyncKeyState(VK_MBUTTON) | GetAsyncKeyState(VK_XBUTTON1) | GetAsyncKeyState(VK_XBUTTON2)) & 0x8000) {
            gesture = Gesture{};
            kde = KdeGesture{};
            return;
        }
        if (!prefs.dynamic) {
            if (kde.sample(ci.ptScreenPos.x,ci.ptScreenPos.y,dpi,now)) activate(now,0);
            return;
        }
        double scale = gesture.sample(ci.ptScreenPos.x, ci.ptScreenPos.y, dpi, now);
        if (scale > 0) activate(now, 1.+(scale-1.)*std::max(1.,(prefs.maximum()-1.)/5.));
    }
    void motion() {
        CURSORINFO ci{sizeof(ci)};
        if (!GetCursorInfo(&ci) || ci.flags != CURSOR_SHOWING) { reset(); return; }
        sample(ci, milliseconds());
    }
    void frame() {
        CURSORINFO ci{sizeof(ci)};
        double now = milliseconds();
        if (!GetCursorInfo(&ci) || ci.flags != CURSOR_SHOWING) { reset(); return; }
        sample(ci, now);
#ifdef KASCADE_PROFILE
        frameTimes.push_back(now);
#endif
        if (!animation.active(now)) { reset(); return; }
        int size = std::clamp(int(std::lround(base * (dpi/96.) * animation.scale(now))), 16, 2048);
        if (!overlay.draw(art.select(ci.hCursor, ULONGLONG(now)), ci.ptScreenPos, size) ||
            !clock.next()) reset();
    }

    static LRESULT CALLBACK procedure(HWND window, UINT msg, WPARAM w, LPARAM l) {
        App* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto create = reinterpret_cast<CREATESTRUCTW*>(l);
            app = static_cast<App*>(create->lpCreateParams);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        }
        if (!app) return DefWindowProcW(window, msg, w, l);
        switch (msg) {
        case showSettings:
            QMetaObject::invokeMethod(qApp,[]{
                for (auto* w:QApplication::topLevelWidgets())
                    if (dynamic_cast<SettingsWindow*>(w)) {
                        w->showNormal(); w->raise(); w->activateWindow();
                    }
            }, Qt::QueuedConnection);
            return 0;
        case applySettings: return app->configure(*reinterpret_cast<Update*>(l));
        case preview:
            if (l) {
                app->reset();
                app->animation.setHold(int(l));
                app->animation.shake(milliseconds(),double(w)/10.);
                if (!app->clock.next()) app->reset();
            } else app->activate(milliseconds(),w ? 5. : app->prefs.maximum());
            return 0;
        case pauseEffect: app->paused=w!=0; app->reset(); return 0;
        case WM_INPUT: app->motion(); return DefWindowProcW(window,msg,w,l);
        case WM_TIMER: if (!app->clock.armed()) app->motion(); return 0;
        case WM_SETTINGCHANGE: app->monitor=nullptr; app->readSize(); return 0;
        case WM_DISPLAYCHANGE: app->monitor=nullptr; app->readRates(); return 0;
        case WM_QUERYENDSESSION: app->reset(); return TRUE;
        case WM_CLOSE: app->reset(); PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(window, msg, w, l);
    }
public:
    HWND window() const { return host; }
    bool init(HINSTANCE instance) {
        magnification = MagInitialize() != FALSE;
        if (!magnification || !baseCursor.recover()) return false;
        WNDCLASSW wc{};
        wc.lpfnWndProc = procedure;
        wc.hInstance = instance;
        wc.lpszClassName = className;
        if (!RegisterClassW(&wc)) return false;
        host = CreateWindowExW(WS_EX_TOOLWINDOW, className, L"Breeze Shake", WS_POPUP,
                               0,0,0,0, nullptr,nullptr,instance,this);
        overlay.window = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT |
                                        WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, className,
                                        L"Breeze Shake Cursor", WS_POPUP,
                                        0,0,1,1,nullptr,nullptr,instance,nullptr);
        if (!host || !overlay.window) return false;
        readSize();
        readRates();
        RAWINPUTDEVICE mouse{1, 2, RIDEV_INPUTSINK, host};
        RegisterRawInputDevices(&mouse, 1, sizeof(mouse));
        // Coarse fallback for pointer sources that do not generate WM_INPUT.
        return clock.handle() && SetTimer(host, 1, 32, nullptr);
    }
    void run() {
        HANDLE timer = clock.handle();
        for (;;) {
            DWORD status = MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT,
                                                       MWMO_INPUTAVAILABLE);
            if (status == WAIT_FAILED) return;
            if (status == WAIT_OBJECT_0 && clock.armed()) frame();
            MSG msg{};
            for (int i = 0; i < 32 && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE); ++i) {
                if (msg.message == WM_QUIT) return;

                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
    }
    ~App() {
        overlay.hide();
        if (host) { KillTimer(host,1); }

        if (overlay.window) DestroyWindow(overlay.window);
        if (host) DestroyWindow(host);
        if (magnification) MagUninitialize();
    }
};

static int desktop(QApplication& app,HWND host) {
    app.setQuitOnLastWindowClosed(false);
    Preferences current=Preferences::load();
    SettingsWindow settings(current,LoadCursorW(nullptr,IDC_ARROW));
    QMenu menu;
    auto open=menu.addAction("");
    auto demo=menu.addAction("");
    auto pause=menu.addAction("");
    pause->setCheckable(true);
    menu.addSeparator();
    auto checkUpdates=menu.addAction("");
    auto exitAction=menu.addAction("");
    QSystemTrayIcon icon;
    ThemeIcons trayIcons(2);
    // Windows lets the user choose different colors for apps and the taskbar.
    auto syncTheme=[&] {
        settings.syncSystemTheme();
        trayIcons.updateTray(icon,darkTheme(L"SystemUsesLightTheme",0));
    };
    syncTheme();
    QTimer watch;
    QObject::connect(&watch,&QTimer::timeout,syncTheme);
    watch.start(1500);
    icon.setContextMenu(&menu);
    auto localize=[&] {
        auto t=[&](const char* ru,const char* en){return textFor(current.english,ru,en);};
        icon.setToolTip("Kascade "+app.applicationVersion()+t(" — встряхни мышь"," — shake to find your pointer"));
        open->setText(t("Настройки…","Settings…"));
        demo->setText(t("Показать эффект","Preview effect"));
        pause->setText(t("Пауза","Pause"));
        checkUpdates->setText(t("Проверить обновления…","Check for updates…"));
        exitAction->setText(t("Выход","Exit"));
    };
    auto apply=[&](const Preferences& p,bool persist) {
        auto fail=[&](const char* ru,const char* en) {
            QMessageBox::warning(&settings,settings.windowTitle(),textFor(p.english,ru,en));
            return false;
        };
        Update update;
        update.prefs=p;
#ifdef KASCADE_PROFILE
        update.persist=false;
#else
        update.persist=persist;
#endif
        update.replaceArt=!persist || p.effectTheme()!=current.effectTheme() ||
            p.color!=current.color || p.usesCustom();
        if (p.usesCustom() && !arrowFrame(Custom,p))
            return fail("Выберите CUR и квадратный SVG до 4 МБ.","Choose a valid CUR and a square SVG up to 4 MB.");
        if (update.replaceArt && !update.art.load(p))
            return fail("Не удалось открыть тему.","Could not load the pointer theme.");
        // The UI owns the retired artwork and releases it after the frame thread swaps maps.
        LRESULT error=SendMessageW(host,applySettings,0,reinterpret_cast<LPARAM>(&update));
        if (error==1) return fail("Windows не удалось применить стрелку.","Windows could not apply this pointer.");
        if (error) return fail("Не удалось сохранить настройки.","Could not save settings.");
        current=p;
        localize();
        return true;
    };
    settings.commit=[&](const Preferences& p){return apply(p,true);};
    settings.previewNow=[&](const Preferences& p){PostMessageW(host,preview,p.limitTenths,p.delay);};
    if (!apply(current,false)) {
        auto fallback=current;
        fallback.normal=fallback.zoom=System;
        if (!apply(fallback,false)) return 1;
        settings.restore(current);
        settings.show();
    }
    QObject::connect(&settings,&QDialog::rejected,[&]{settings.restore(current);});
    auto show=[&]{settings.showNormal();settings.raise();settings.activateWindow();};
    QObject::connect(open,&QAction::triggered,show);
    QObject::connect(&icon,&QSystemTrayIcon::activated,[&](auto reason){
        if (reason==QSystemTrayIcon::Trigger) show();
    });
    QObject::connect(demo,&QAction::triggered,[&]{PostMessageW(host,preview,0,0);});
    QObject::connect(pause,&QAction::toggled,[&](bool on){PostMessageW(host,pauseEffect,on,0);});
    QObject::connect(exitAction,&QAction::triggered,&app,&QApplication::quit);
    icon.show();
    Releases::Updater updater;
    updater.progress=[&](int percent){settings.updateProgress(percent);};
    auto tr=[&](const char* ru,const char* en){return textFor(current.english,ru,en);};
    auto status=[&](bool manual,QString message){
        if (manual) QMessageBox::information(settings.isVisible()?&settings:nullptr,"Kascade",message);
        else icon.showMessage("Kascade",message);
    };
    auto check=[&](bool manual) {
        if (updater.busy) {
            if (manual) status(true,tr("Идёт проверка или загрузка.","Checking or downloading an update."));
            return;
        }
        if (!manual && !current.updates) return;
        updater.check([&,manual](Releases::Asset asset){
            if (asset.version.isNull()) {
                if (manual) status(true,tr("Не удалось получить данные о релизе с GitHub. Попробуйте позже.",
                    "Could not verify release information from GitHub. Try again later."));
                return;
            }
            if (asset.version<=QVersionNumber::fromString(app.applicationVersion())) {
                if (manual) status(true,tr("Установлена актуальная версия ","You're up to date · ")+app.applicationVersion());
                return;
            }
            const QString available=tr("Доступна версия ","Update available · ")+asset.version.toString();
            if (!manual && !current.updates) return;
            if (!Releases::installed()) {
                if (manual && QMessageBox::question(&settings,"Kascade",available+
                    tr("\nОткрыть страницу портативной версии?","\nOpen the portable release page?"))==QMessageBox::Yes)
                    QDesktopServices::openUrl(QUrl(Releases::home+"/releases/latest"));
                else if (!manual) status(false,available);
                return;
            }
            if (!manual && (current.updates!=2 || settings.isVisible() || settings.hasDraft(current))) {
                status(false,available);
                return;
            }
            if (manual && QMessageBox::question(&settings,"Kascade",available+
                    tr("\nСкачать, проверить и установить? Kascade перезапустится.",
                       "\nDownload, verify and install? Kascade will restart."))!=QMessageBox::Yes) return;
            if (manual && settings.hasDraft(current)) {
                if (QMessageBox::question(&settings,"Kascade",tr("Сохранить изменения перед обновлением?",
                        "Save changes before updating?"))!=QMessageBox::Yes || !settings.saveForUpdate()) return;
            }
            checkUpdates->setEnabled(false);
            settings.updateProgress(0);
            icon.showMessage("Kascade",tr("Загрузка обновления…","Downloading update…"));
            updater.download(asset,[&,asset,manual](const QByteArray& data){
                checkUpdates->setEnabled(true);
                settings.updateProgress(-1);
                if (!manual && current.updates!=2) return;
                if (data.isEmpty()) {
                    status(manual,tr("Ошибка загрузки или проверки SHA-256.","Download or SHA-256 verification failed."));
                    return;
                }
                if (settings.hasDraft(current) || (!manual && settings.isVisible()) || app.activeModalWidget()) {
                    status(manual,tr("Завершите настройку и повторите проверку.","Finish editing settings and check again."));
                    return;
                }
                if (Releases::Updater::install(asset,data)) settings.hide();
                else status(manual,tr("Не удалось запустить установщик.","Could not start the installer."));
            });
        });
    };
    settings.checkNow=[&]{check(true);};
    QObject::connect(checkUpdates,&QAction::triggered,[&]{check(true);});
    QTimer periodic;
#ifndef KASCADE_PROFILE
    QObject::connect(&periodic,&QTimer::timeout,[&]{check(false);});
    periodic.start(24*60*60*1000);
    QTimer::singleShot(30000,&updater,[&]{check(false);});
#endif
    if (app.arguments().contains("--settings")) show();
#ifdef KASCADE_PROFILE
    settings.show();
    QTimer test;
    int step=0;
    QObject::connect(&test,&QTimer::timeout,[&]{
        if (step==36) {app.quit();return;}
        PostMessageW(host,preview,step%2,0);
        double start=milliseconds();
        settings.cycle(step);
        settings.repaint();
        auto elapsed=milliseconds()-start;
        std::ofstream log("ui-times.txt",std::ios::app);
        log<<step<<" "<<app.style()->objectName().toStdString()<<" "<<app.palette().window().color().name().toStdString()<<" "<<elapsed<<"\n";
        if (step<9) settings.grab().scaledToWidth(550,Qt::SmoothTransformation).save(QString("ui-%1.png").arg(step));
        ++step;
    });
    test.start(180);
#endif
    return app.exec();
}

int main(int argc,char** argv) {
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\KDE.BreezeShake.Singleton.1");
    if (!mutex) return 1;
    if (GetLastError()==ERROR_ALREADY_EXISTS) {
        if (auto window=FindWindowW(className,L"Breeze Shake")) PostMessageW(window,showSettings,0,0);
        CloseHandle(mutex);
        return 0;
    }
    QApplication app(argc,argv);
    app.setApplicationName("Kascade");
    app.setApplicationVersion("1.3.0");
    if (!QFontDatabase::families().contains("Segoe Fluent Icons"))
        QFont::insertSubstitution("Segoe Fluent Icons","Segoe MDL2 Assets");
    std::promise<HWND> ready;
    auto future=ready.get_future();
    std::thread worker([&]{
        App engine;
        if (!engine.init(GetModuleHandleW(nullptr))) { ready.set_value(nullptr); return; }
        ready.set_value(engine.window());
        engine.run();
        QMetaObject::invokeMethod(&app,&QApplication::quit,Qt::QueuedConnection);
    });
    HWND host=future.get();
    int result=1;
    if (host) {
        result=desktop(app,host);
        PostMessageW(host,WM_CLOSE,0,0);
    } else {
        QMessageBox::critical(nullptr,"Kascade",textFor(Preferences::load().english,
            "Не удалось запустить шейкер курсора.","Could not start the cursor effect."));
    }
    worker.join();
#ifdef KASCADE_PROFILE
    std::ofstream frames("frame-times.txt");
    for (size_t i=1;i<frameTimes.size();++i) frames<<frameTimes[i]-frameTimes[i-1]<<"\n";
#endif
    CloseHandle(mutex);
    return result;
}
