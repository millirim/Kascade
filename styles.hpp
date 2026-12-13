#pragma once
#include <QtWidgets/QtWidgets>

// Keep the platform and Fusion styles untouched. The optional skins use Qt
// controls with their normal keyboard navigation, accessibility and DPI scaling.
inline void applyDesign(QDialog& window,int selected,bool dark) {
    const bool win11=QOperatingSystemVersion::current().microVersion()>=22000;
    if (selected==0) selected=win11?1:3;
    QString base="Fusion";
    if (selected==1) base="windows11";
    if (selected==3 && !dark) base="windowsvista";
    if (selected==4) base="Windows";
    window.setStyleSheet({});
    if (qApp->style()->objectName().compare(base,Qt::CaseInsensitive)!=0)
        if (!QApplication::setStyle(base)) QApplication::setStyle("Fusion");
    QGuiApplication::styleHints()->setColorScheme(dark?Qt::ColorScheme::Dark:Qt::ColorScheme::Light);
    if (selected<=2 || (selected==3 && !dark)) return;
    if (selected==4) {
        auto colors=dark ? qApp->palette() : qApp->style()->standardPalette();
        if (!dark) {
            colors.setColor(QPalette::Window,QColor("#c0c0c0"));
            colors.setColor(QPalette::Button,QColor("#c0c0c0"));
            colors.setColor(QPalette::Highlight,QColor("#000080"));
        }
        window.setPalette(colors);
        return;
    }
    struct Skin { const char *bg, *panel, *line, *accent, *button; int radius,pad; };
    const Skin ten{"#202020","#292929","#858585","#0078d4","#383838",0,5};
    const Skin aero{"#eef5fc","#ffffff","#91aabd","#176bb3","#e3edf6",3,4};
    const Skin gnome{"#fafafa","#ffffff","#deddda","#1c71d8","#ebebeb",10,7};
    const Skin breeze{"#eff0f1","#fcfcfc","#b3b7ba","#0079b8","#eff0f1",3,5};
    const Skin mac{"#ececef","#f9f9fa","#cfcfd3","#006fe6","#ffffff",7,5};
    Skin s=selected==3?ten:selected==5?aero:selected==6?gnome:selected==7?breeze:mac;
    if (dark && selected!=3) {
        s.bg=selected==7?"#1b1e20":selected==6?"#242424":"#202023";
        s.panel=selected==7?"#232629":"#303033";
        s.line=selected==7?"#586167":"#535356";
        s.button=selected==7?"#31363b":"#424246";
    }
    QString fill=s.button;
    if (selected==5)
        fill=dark?"qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #515c68,stop:0.49 #394856,stop:0.5 #2d3844,stop:1 #364758)":
                  "qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 white,stop:0.49 #eff6ff,stop:0.5 #dceafb,stop:1 #f0f6fd)";
    const QString css=QStringLiteral(R"(
        SettingsWindow, QDialog { background:%1; }
        QGroupBox { background:%2; border:1px solid %3; border-radius:%6px;
                    margin-top:8px; padding:11px 6px 5px; }
        QGroupBox::title { subcontrol-origin:margin; left:11px; padding:0 4px; }
        QComboBox, QDoubleSpinBox, QPushButton {
            min-height:18px; padding:%7px 9px; border-radius:%6px;
            background:%5; border:1px solid %3; }
        QComboBox:hover, QDoubleSpinBox:hover, QPushButton:hover, QComboBox:focus,
        QDoubleSpinBox:focus, QPushButton:focus { border-color:%4; }
        QPushButton#save, QPushButton:pressed { background:%4; border:1px solid %4; color:white; }
        QPushButton#save:hover { border-color:palette(text); }
        QComboBox QAbstractItemView { selection-background-color:%4; selection-color:white; }
        QTabBar::tab { padding:6px 12px; border-bottom:2px solid transparent; }
        QTabBar::tab:selected { border-bottom-color:%4; }
        QTabWidget::pane { border:none; }
    )").arg(s.bg,s.panel,s.line,s.accent,fill).arg(s.radius).arg(s.pad);
    window.setStyleSheet(css);
}
