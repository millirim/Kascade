#pragma once
#include "base_cursor.hpp"
#include "icons.hpp"
#include "styles.hpp"
#include <QtWidgets/QtWidgets>
#include <dwmapi.h>
#include <shlobj.h>
#include <functional>

inline QString textFor(bool english, const char* ru, const char* en) {
    return QString::fromUtf8(english ? en : ru);
}

class SettingsWindow : public QDialog {
    Preferences draft;
    ThemeIcons windowIcons{1};
    bool appliedDark=false;
    QTabWidget tabs;
    QWidget motionTab, customTab, appTab;
    QGroupBox service, appearance, files, movement;
    QDoubleSpinBox limit;
    QPushButton check, test;
    QLabel engineLabel, updatesLabel, version;
    QComboBox language, scheme, design, normal, zoom, engine, delay, updates;
    QLabel languageLabel, schemeLabel, designLabel, normalLabel, zoomLabel, limitLabel, delayLabel;
    QLabel left, right, curPath, svgPath;
    QPushButton color, cur, svg, save, cancel;
    QPushButton startup;
    QPushButton startupSettings;
    QTranslator russian;
    QPixmap original;
    bool translating = false;
    QString t(const char* ru, const char* en) const { return textFor(draft.english,ru,en); }

    void translate() {
        static const char* names[] = {"Current Windows pointer","KDE · Breeze","KDE · Breeze Light",
            "GNOME · Adwaita","macOS · Dark","macOS · Light","Windows · White","Windows · Black",
            "Windows · Custom color","Custom CUR + SVG"};
        if (draft.english && translating) {
            qApp->removeTranslator(&russian);
            translating=false;
        } else if (!draft.english && !translating) {
            translating=qApp->installTranslator(&russian);
        }
        setWindowTitle(t("Kascade · Настройки","Kascade · Settings"));
        tabs.setTabText(0,t("Курсор","Cursor"));
        tabs.setTabText(1,t("Свои файлы","Custom files"));
        tabs.setTabText(2,t("Приложение","Application"));
        engineLabel.setText(t("Режим увеличения","Zoom mode"));
        engine.setItemText(1,t("По размаху","Motion-based"));
        check.setText(t("Проверить обновления","Check for updates"));
        test.setText(t("Предпросмотр","Preview"));
        service.setTitle(t("Запуск и обновления","Startup and updates"));
        updatesLabel.setText(t("Обновления","Updates"));
        updates.setItemText(0,t("Вручную","Manual"));
        updates.setItemText(1,t("Уведомлять","Notify me"));
        updates.setItemText(2,t("Устанавливать автоматически","Install automatically"));
        version.setText("Kascade "+qApp->applicationVersion());
        startup.setText(t("Автозапуск…","Start at sign-in…"));
        startupSettings.setText(t("Автозагрузка Windows","Windows startup apps"));
        limit.setLocale(QLocale(draft.english?QLocale::English:QLocale::Russian));
        languageLabel.setText(t("Язык","Language"));
        schemeLabel.setText(t("Тема","Theme"));
        designLabel.setText(t("Стиль","Style"));
        appearance.setTitle(t("Интерфейс","Appearance"));
        movement.setTitle(t("Встряхивание","Shake effect"));
        files.setTitle(t("Своя пара","Custom pointer"));
        auto automatic=t("Системная","System");
        scheme.setItemText(0,automatic);
        scheme.setItemText(1,t("Светлая","Light"));
        scheme.setItemText(2,t("Тёмная","Dark"));
        design.setItemText(0,t("Системный","System"));
        normalLabel.setText(t("Обычная стрелка","Standard pointer"));
        zoomLabel.setText(t("При встряхивании","Magnified pointer"));
        for (int i=0;i<ThemeCount;++i) {
            QString name=draft.english ? QString::fromUtf8(names[i]) : QString::fromWCharArray(themeNames[i]);
            normal.setItemText(i,name);
            zoom.setItemText(i,i ? name : t("По базовой теме","Match standard pointer"));
        }
        limitLabel.setText(t("Максимальный масштаб","Maximum scale"));
        delayLabel.setText(t("Пауза до уменьшения","Delay before shrinking"));
        for (int i=0;i<delay.count();++i)
            delay.setItemText(i,delay.itemData(i).toString()+t(" мс"," ms"));
        delay.setItemText(delay.findData(2000),t("2 000 мс · KDE","2,000 ms · KDE"));
        color.setText(t("Цвет Windows…","Windows color…"));
        cur.setText(t("Открыть CUR…","Choose CUR…"));
        svg.setText(t("Открыть SVG…","Choose SVG…"));
        save.setText(t("Сохранить","Save"));
        cancel.setText(t("Свернуть","Minimize"));
        refresh();
    }
    static bool systemDark() { return darkTheme(L"AppsUseLightTheme",1); }
    void applyStyle() {
        BOOL dark=draft.mode==2 || (draft.mode==0 && systemDark());
        appliedDark=dark;
        const auto& icon=windowIcons.forBackground(dark);
        if (qApp->windowIcon().cacheKey()!=icon.cacheKey()) qApp->setWindowIcon(icon);
        setPalette(QPalette());
        applyDesign(*this,draft.style,dark);
        if (FAILED(DwmSetWindowAttribute(HWND(winId()),20,&dark,sizeof(dark))))
            DwmSetWindowAttribute(HWND(winId()),19,&dark,sizeof(dark));
        refresh();
        adjustSize();
    }
    void refresh() {
        draft.normal=normal.currentIndex();
        draft.zoom=zoom.currentIndex();
        draft.limitTenths=qRound(limit.value()*10);
        draft.dynamic=engine.currentIndex();
        draft.updates=updates.currentIndex();
        draft.delay=delay.currentData().toInt();
        color.setEnabled(draft.normal==WinColor || draft.effectTheme()==WinColor);
        auto showPath=[](QLabel& label,const wchar_t* path,QString hint) {
            QString file=QString::fromWCharArray(path);
            label.setText(file.isEmpty()?hint:label.fontMetrics().elidedText(QFileInfo(file).fileName(),Qt::ElideMiddle,300));
            label.setToolTip(file);
        };
        showPath(curPath,draft.cur,t("Указатель .cur","Pointer file (.cur)"));
        showPath(svgPath,draft.svg,t("Квадратный SVG до 4 МБ","Square SVG up to 4 MB"));
        for (auto* label:{&left,&right}) {
            bool enlarged=label==&right;
            int theme=enlarged ? draft.effectTheme() : draft.normal;
            double ratio=devicePixelRatioF();
            int n=qRound((enlarged ? 88 : 32)*ratio);
            QPixmap image;
            if (theme==System) image=original.scaled(n,n,Qt::KeepAspectRatio,Qt::SmoothTransformation);
            else if (theme==Custom && !enlarged) {
                if (auto cursor=loadCustomCursor(draft,n)) {
                    image=QPixmap::fromImage(QImage::fromHICON(cursor));
                    DestroyCursor(cursor);
                }
            } else if (auto f=arrowFrame(theme,draft)) {
                auto bitmap=f->doc->renderToBitmap(n,n);
                if (bitmap.data()) image=QPixmap::fromImage(QImage(bitmap.data(),n,n,bitmap.stride(),QImage::Format_ARGB32_Premultiplied).copy());
            }
            image.setDevicePixelRatio(ratio);
            label->setPixmap(image);
        }
    }
    void startupHelp() {
        QMessageBox dialog(this);
        dialog.setWindowTitle(t("Автозапуск Kascade","Start Kascade at sign-in"));
        dialog.setText(t("Управление автозапуском доступно в диспетчере задач Windows.",
                         "Manage sign-in launch from Windows Task Manager."));
        dialog.setInformativeText(t(
            "При установке выберите «Запускать Kascade при входе в Windows». "
            "В диспетчере задач откройте «Автозагрузка» и найдите Kascade. "
            "Для портативной версии можно вручную создать ярлык Kascade.exe в папке автозагрузки.",
            "Choose “Start Kascade when I sign in to Windows” in Setup. "
            "Look for Kascade under Startup apps in Task Manager. "
            "For portable copies, you can manually add a shortcut to Kascade.exe in your Startup folder."));
        auto folders=dialog.addButton(t("Открыть обе папки","Open both folders"),QMessageBox::ActionRole);
        dialog.addButton(QMessageBox::Close);
        dialog.exec();
        if (dialog.clickedButton()!=folders) return;
        wchar_t* folder=nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_Startup,0,nullptr,&folder))) {
            QMessageBox::warning(this,windowTitle(),t("Не удалось открыть папку.","Couldn't open the Startup folder."));
            return;
        }
        const QString location=QString::fromWCharArray(folder);
        CoTaskMemFree(folder);
        QDesktopServices::openUrl(QUrl::fromLocalFile(QCoreApplication::applicationDirPath()));
        QDesktopServices::openUrl(QUrl::fromLocalFile(location));
    }
    void browse(bool vector) {
        auto file=QFileDialog::getOpenFileName(this,vector?svg.text():cur.text(),{},
            vector?"SVG (*.svg)":"CUR (*.cur)",nullptr,QFileDialog::DontUseNativeDialog);
        if (file.isEmpty()) return;
        if (file.size()>=MAX_PATH) {
            QMessageBox::warning(this,windowTitle(),t("Выберите более короткий путь.","Choose a shorter file path."));
            return;
        }
        auto path=QDir::toNativeSeparators(file).toStdWString();
        if (vector) wcscpy_s(draft.svg,path.c_str());
        else wcscpy_s(draft.cur,path.c_str());
        (vector?zoom:normal).setCurrentIndex(Custom);
        refresh();
    }
public:
    void syncSystemTheme() {
        if (draft.mode==0 && appliedDark!=systemDark()) applyStyle();
    }
    std::function<bool(const Preferences&)> commit;
    std::function<void()> checkNow;
    void updateProgress(int percent) {
        check.setEnabled(percent<0);
        check.setText(percent<0?t("Проверить обновления","Check for updates"):
            t("Загрузка · ","Downloading · ")+QString::number(percent)+"%");
    }
    std::function<void(const Preferences&)> previewNow;
    bool hasDraft(const Preferences& p) const { return memcmp(&draft,&p,sizeof(p))!=0; }
    bool saveForUpdate() {
        if (!commit(draft)) return false;
        hide();
        return true;
    }
    explicit SettingsWindow(const Preferences& initial,HCURSOR cursor) {
        original=QPixmap::fromImage(QImage::fromHICON(cursor));
        if (!russian.load("qtbase_ru",QCoreApplication::applicationDirPath()+"/translations"))
            qWarning("Russian Qt translation is unavailable");
        setWindowFlag(Qt::WindowContextHelpButtonHint,false);
        auto root=new QVBoxLayout(this);
        root->setContentsMargins(16,14,16,14);
        root->setSpacing(12);
        tabs.addTab(&motionTab,"");
        tabs.addTab(&customTab,"");
        tabs.addTab(&appTab,"");
        root->addWidget(&tabs);
        auto cursorLayout=new QVBoxLayout(&motionTab);
        auto fileLayout=new QVBoxLayout(&customTab);
        auto appLayout=new QVBoxLayout(&appTab);
        auto options=new QGridLayout(&service);
        auto top=new QGridLayout(&appearance);
        auto controls=new QGridLayout(&movement);
        auto pair=new QGridLayout(&files);
        auto field=[](QGridLayout* layout,int col,QLabel& label,QComboBox& box) {
            layout->addWidget(&label,0,col);
            layout->addWidget(&box,1,col);
            layout->setColumnStretch(col,1);
            label.setBuddy(&box);
            box.setMinimumContentsLength(10);
            box.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        };
        field(top,0,languageLabel,language); field(top,1,schemeLabel,scheme); field(top,2,designLabel,design);
        field(controls,0,normalLabel,normal); field(controls,1,zoomLabel,zoom);
        controls->addWidget(&left,2,0); controls->addWidget(&right,2,1);
        for (auto* label:{&left,&right}) {
            label->setFixedHeight(94);
            label->setAlignment(Qt::AlignCenter);
            label->setBackgroundRole(QPalette::Base);
            label->setAutoFillBackground(true);
        }
        controls->addWidget(&color,3,0,Qt::AlignLeft);
        controls->addWidget(&test,3,1,Qt::AlignRight);
        controls->addWidget(&engineLabel,6,0);
        controls->addWidget(&engine,6,1);
        engine.addItems({"KDE Plasma",""});
        updates.addItems({"","",""});
        options->addWidget(&startup,0,0);
        options->addWidget(&startupSettings,0,1);
        options->addWidget(&updatesLabel,1,0);
        options->addWidget(&updates,1,1);
        options->addWidget(&version,2,0);
        options->addWidget(&check,2,1);
        connect(&check,&QPushButton::clicked,this,[this]{if(checkNow)checkNow();});
        connect(&test,&QPushButton::clicked,this,[this]{if(previewNow)previewNow(draft);});
        controls->addWidget(&limitLabel,4,0); controls->addWidget(&delayLabel,4,1);
        controls->addWidget(&limit,5,0); controls->addWidget(&delay,5,1);
        pair->addWidget(&cur,0,0); pair->addWidget(&svg,1,0);
        pair->addWidget(&curPath,0,1); pair->addWidget(&svgPath,1,1);
        pair->setColumnStretch(1,1);
        for (auto* label:{&curPath,&svgPath}) label->setTextFormat(Qt::PlainText);
        cursorLayout->addWidget(&movement);
        fileLayout->addWidget(&files); fileLayout->addStretch();
        appLayout->addWidget(&appearance); appLayout->addWidget(&service); appLayout->addStretch();
        auto actions=new QHBoxLayout;
        save.setObjectName("save");
        connect(&startupSettings,&QPushButton::clicked,this,[]{
            QDesktopServices::openUrl(QUrl("ms-settings:startupapps"));
        });
        connect(&startup,&QPushButton::clicked,this,&SettingsWindow::startupHelp);
        actions->addStretch(); actions->addWidget(&save); actions->addWidget(&cancel);
        root->addLayout(actions);
        setMinimumWidth(524);
        save.setDefault(true);
        language.addItems({"Русский","English"});
        scheme.addItems({"System","Light","Dark"});
        design.addItems({"System","Windows 11","Fusion","Windows 10","Windows 95","Aero","GNOME","KDE Breeze","macOS"});
        for (int i=0;i<ThemeCount;++i) { normal.addItem(""); zoom.addItem(""); }
        limit.setRange(1.5,32.0);
        limit.setSingleStep(.5);
        limit.setDecimals(1);
        limit.setSuffix("×");
        limit.setKeyboardTracking(false);
        for (int ms:{200,250,350,500,750,1000,1500,2000}) delay.addItem("",ms);
        // Initialize the Windows style and its font cache before showing the first dialog.
        auto warmup=initial;
        warmup.style=1;
        restore(warmup);
        grab();
        restore(initial);
        connect(&language,&QComboBox::currentIndexChanged,this,[this](int i){draft.english=i;translate();});
        connect(&scheme,&QComboBox::currentIndexChanged,this,[this](int i){draft.mode=i;applyStyle();});
        connect(&design,&QComboBox::currentIndexChanged,this,[this](int i){draft.style=i;applyStyle();});
        connect(&limit,&QDoubleSpinBox::valueChanged,this,[this](double x){draft.limitTenths=qRound(x*10);});
        for (auto* box:{&normal,&zoom,&engine,&updates,&delay})
            connect(box,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        connect(&cur,&QPushButton::clicked,this,[this]{browse(false);});
        connect(&svg,&QPushButton::clicked,this,[this]{browse(true);});
        connect(&color,&QPushButton::clicked,this,[this]{
            QColor chosen=QColorDialog::getColor(QColor(GetRValue(draft.color),GetGValue(draft.color),GetBValue(draft.color)),
                this,color.text(),QColorDialog::DontUseNativeDialog);
            if (chosen.isValid()) {
                draft.color=RGB(chosen.red(),chosen.green(),chosen.blue());
                refresh();
            }
        });
        connect(&save,&QPushButton::clicked,this,[this]{ if (commit(draft)) accept(); });
        connect(&cancel,&QPushButton::clicked,this,&QWidget::hide);
    }
    void restore(const Preferences& p) {
        draft=p;
        QSignalBlocker a(language), b(scheme), c(design), d(normal), e(zoom), f(limit), g(delay),h(engine),i(updates);
        language.setCurrentIndex(p.english); scheme.setCurrentIndex(p.mode); design.setCurrentIndex(p.style);
        normal.setCurrentIndex(p.normal); zoom.setCurrentIndex(p.zoom); limit.setValue(p.maximum());
        engine.setCurrentIndex(p.dynamic); updates.setCurrentIndex(p.updates);
        delay.setCurrentIndex(std::max(0,delay.findData(p.delay)));
        translate(); applyStyle();
    }
#ifdef KASCADE_PROFILE
    void cycle(int i) {
        design.setCurrentIndex(i%3); scheme.setCurrentIndex((i/3)%3);
        language.setCurrentIndex(i%2); zoom.setCurrentIndex(1+i%8);
        commit(draft);
    }
#endif
};
