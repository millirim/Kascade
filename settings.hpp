#pragma once
#include "base_cursor.hpp"
#include "icons.hpp"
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
    QString platformStyle = QApplication::style()->objectName();
    QGroupBox appearance, files, movement;
    QComboBox language, scheme, design, normal, zoom, limit, delay;
    QLabel languageLabel, schemeLabel, designLabel, normalLabel, zoomLabel, limitLabel, delayLabel;
    QLabel left, right, curPath, svgPath;
    QPushButton color, cur, svg, save, cancel;
    QPushButton startup;
    QLabel startupSettings;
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
        startup.setText(t("Автозапуск…","Start at sign-in…"));
        startupSettings.setText("<a href=\"ms-settings:startupapps\">"+
            t("Автозагрузка Windows","Windows startup apps")+"</a>");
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
        color.setText(t("Цвет Windows…","Windows color…"));
        cur.setText(t("Открыть CUR…","Choose CUR…"));
        svg.setText(t("Открыть SVG…","Choose SVG…"));
        save.setText(t("Сохранить","Save"));
        cancel.setText(t("Отмена","Cancel"));
        refresh();
    }
    static bool systemDark() { return darkTheme(L"AppsUseLightTheme",1); }
    void applyStyle() {
        auto hints=QGuiApplication::styleHints();
        BOOL dark=draft.mode==2 || (draft.mode==0 && systemDark());
        appliedDark=dark;
        const auto& icon=windowIcons.forBackground(dark);
        if (qApp->windowIcon().cacheKey()!=icon.cacheKey()) qApp->setWindowIcon(icon);
        QString key = draft.style==0 ? platformStyle : draft.style==1 ? "windows11" : "Fusion";
        if (dark && key=="windowsvista") key="windows11";
        if (key.compare(qApp->style()->objectName(),Qt::CaseInsensitive)!=0)
            QApplication::setStyle(key);
        hints->setColorScheme(dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
        if (FAILED(DwmSetWindowAttribute(HWND(winId()),20,&dark,sizeof(dark))))
            DwmSetWindowAttribute(HWND(winId()),19,&dark,sizeof(dark));
        refresh();
        adjustSize();
    }
    void refresh() {
        draft.normal=normal.currentIndex();
        draft.zoom=zoom.currentIndex();
        draft.limit=limit.currentIndex()+2;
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
        dialog.setText(t("Автозапуском управляет Windows. Kascade сам не меняет этот параметр.",
                         "Windows controls startup. Kascade never changes this setting for you."));
        dialog.setInformativeText(t(
            "Чтобы включить автозапуск, поместите ярлык Kascade.exe в папку «Автозагрузка». "
            "Используйте сам файл программы, так как ярлык в «Пуске» открывает настройки. "
            "Чтобы отключить автозапуск, удалите созданный ярлык.",
            "To start in the tray, put a shortcut to Kascade.exe in your Startup folder. "
            "Use the executable because the Start menu shortcut opens settings. "
            "To turn it off, remove the shortcut you created."));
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
    explicit SettingsWindow(const Preferences& initial,HCURSOR cursor) {
        original=QPixmap::fromImage(QImage::fromHICON(cursor));
        if (!russian.load("qtbase_ru",QCoreApplication::applicationDirPath()+"/translations"))
            qWarning("Russian Qt translation is unavailable");
        setWindowFlag(Qt::WindowContextHelpButtonHint,false);
        auto root=new QVBoxLayout(this);
        root->setContentsMargins(16,14,16,14);
        root->setSpacing(12);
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
        controls->addWidget(&color,3,0,1,2,Qt::AlignLeft);
        controls->addWidget(&limitLabel,4,0); controls->addWidget(&delayLabel,4,1);
        controls->addWidget(&limit,5,0); controls->addWidget(&delay,5,1);
        pair->addWidget(&cur,0,0); pair->addWidget(&svg,1,0);
        pair->addWidget(&curPath,0,1); pair->addWidget(&svgPath,1,1);
        pair->setColumnStretch(1,1);
        for (auto* label:{&curPath,&svgPath}) label->setTextFormat(Qt::PlainText);
        root->addWidget(&appearance); root->addWidget(&movement); root->addWidget(&files);
        auto actions=new QHBoxLayout;
        actions->addWidget(&startup);
        startupSettings.setOpenExternalLinks(true);
        actions->addWidget(&startupSettings);
        connect(&startup,&QPushButton::clicked,this,&SettingsWindow::startupHelp);
        actions->addStretch(); actions->addWidget(&save); actions->addWidget(&cancel);
        root->addLayout(actions);
        setMinimumWidth(524);
        save.setDefault(true);
        language.addItems({"Русский","English"});
        scheme.addItems({"System","Light","Dark"});
        design.addItems({"System","Windows 11","Fusion"});
        for (int i=0;i<ThemeCount;++i) { normal.addItem(""); zoom.addItem(""); }
        for (int i=2;i<=6;++i) limit.addItem(QString::number(i)+"×");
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
        for (auto* box:{&normal,&zoom,&limit,&delay})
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
        connect(&cancel,&QPushButton::clicked,this,&QDialog::reject);
    }
    void restore(const Preferences& p) {
        draft=p;
        QSignalBlocker a(language), b(scheme), c(design), d(normal), e(zoom), f(limit), g(delay);
        language.setCurrentIndex(p.english); scheme.setCurrentIndex(p.mode); design.setCurrentIndex(p.style);
        normal.setCurrentIndex(p.normal); zoom.setCurrentIndex(p.zoom); limit.setCurrentIndex(p.limit-2);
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
