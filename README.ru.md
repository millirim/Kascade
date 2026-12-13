<p align="center"><img src="app-icon.svg" width="76" alt=""></p>
<h1 align="center">Kascade</h1>
<p align="center"><strong>Потеряли курсор на экране? Покачайте мышью.</strong><br>
Выберите пошаговый режим KDE Plasma или плавное увеличение по размаху движений.</p>
<p align="center"><a href="README.md">English</a> · <strong>Русский</strong></p>
<p align="center">
  <a href="https://github.com/millirim/Kascade/releases/latest/download/Kascade-Setup-x64.exe"><img alt="Скачать для Windows x64" src="https://img.shields.io/badge/Скачать-Windows_x64-242424?style=for-the-badge"></a>
  <a href="https://github.com/millirim/Kascade/releases/latest"><img alt="Последняя версия" src="https://img.shields.io/github/v/release/millirim/Kascade?style=for-the-badge&amp;color=555555"></a>
</p>

<p align="center"><img width="880" src="docs/kascade.gif" alt="С ростом размаха курсор Breeze увеличивается, затем плавно возвращается к обычному размеру."></p>

## Первый запуск

1. [Скачайте установщик для Windows 10 или 11 x64](https://github.com/millirim/Kascade/releases/latest/download/Kascade-Setup-x64.exe). Он ставит Kascade для текущего пользователя без прав администратора. Ярлык на рабочем столе можно добавить по желанию.
2. Откройте **Kascade** из меню «Пуск». Закройте настройки, и приложение останется в трее. Нажмите на три стрелки, чтобы вернуться к настройкам.
3. Быстро покачайте мышью. В режиме KDE первый жест увеличит указатель до **3×**, а каждый следующий добавит **1×** до заданного предела. Режим «По размаху» показан на анимации выше.

Правой кнопкой мыши откройте меню, чтобы **посмотреть эффект**, **поставить его на паузу** или **выйти**. Повторный запуск EXE открывает настройки. При выходе Kascade возвращает исходный указатель.

## Установка и автозапуск

**Портативная версия** · [Скачать ZIP](https://github.com/millirim/Kascade/releases/latest/download/Kascade-Windows-x64.zip). Распакуйте весь архив и запустите `Kascade.exe`. Библиотеки Qt должны остаться рядом с программой. Перед переходом на установщик выйдите из портативной копии через трей.

**Автозапуск** · Выберите «Запускать Kascade при входе в Windows» в установщике. Управляйте запуском через диспетчер задач → Автозагрузка или через «Приложение → Автозагрузка Windows». Ярлык автозапуска открывает только трей. [Справка Microsoft](https://support.microsoft.com/en-us/windows/experience/startup-boot/configure-startup-applications-in-windows)

**Обновления** · В меню трея или на вкладке «Приложение» нажмите «Проверить обновления». По умолчанию Kascade проверяет стабильные версии на GitHub после запуска и раз в сутки. Доступны ручной режим, уведомления и автоматическая установка. Установщик проверяется по SHA-256 из GitHub API. Автоустановка требует установленной версии и не прерывает редактирование. Портативная версия предлагает открыть страницу релиза.

**Свернуть** прячет окно в трей и оставляет черновик в памяти. **Сохранить** применяет изменения. Удаление через параметры Windows сохраняет настройки.

## Настройка

| Параметр | Что можно изменить |
| --- | --- |
| Обычная стрелка | Оставьте текущий указатель Windows или выберите другую стрелку. |
| При встряхивании | Используйте ту же тему или подберите более контрастную. Каждый кадр рисуется из SVG. |
| Максимальный масштаб | Введите от 1,5× до 32× с точностью 0,1×. По умолчанию 12×. Предел отрисовки составляет 2048 физических пикселей. |
| Пауза до уменьшения | По умолчанию 2000 мс после последнего жеста. Оба перехода занимают по 200 мс с кривой InOutCubic. |
| Интерфейс | Системный стиль различает Windows 10 и 11. Доступны Fusion, Windows 10, Windows 11, Windows 95 и оформления в духе Aero, GNOME, KDE Breeze и macOS. |

В режиме KDE окно распознавания составляет 1000 мс. Для одного жеста нужен размах минимум 100 логических пикселей и путь длиннее четырёх диагоналей области движения. При обновлении старые значения по умолчанию 6× и 250 мс заменяются на 12× и 2000 мс. [Параметры KWin](https://github.com/KDE/kwin/blob/master/src/plugins/shakecursor/shakecursorconfig.kcfg) · [Тайминги эффекта](https://github.com/KDE/kwin/blob/master/src/plugins/shakecursor/shakecursor.cpp)

<p align="center"><img src="docs/settings-ru.png" width="524" alt="Настройки на русском языке в светлом стиле Windows 10 с темами Breeze и Breeze Light"></p>

### Свой курсор

В папке `Templates` лежат восемь пар файлов для KDE Breeze, Breeze Light, GNOME Adwaita, двух вариантов macOS и трёх вариантов Windows. Чтобы подобрать оттенок стрелки, выберите **Windows · свой цвет**.

Скопируйте пару в постоянную папку. Нажмите **Открыть CUR…** для обычной стрелки и **Открыть SVG…** для увеличенной. Проверьте, что кончики стрелок совпадают, а холст SVG квадратный. Максимальный размер SVG составляет 4 МБ. Нажмите **Сохранить** и оставьте файлы по выбранным путям.

Kascade распознаёт стандартные указатели Windows для текста, ссылок и изменения размера окна. Если приложение рисует собственный курсор, при увеличении может появиться стрелка Breeze.

## Сборка и тесты

[![Сборка Windows](https://github.com/millirim/Kascade/actions/workflows/windows.yml/badge.svg)](https://github.com/millirim/Kascade/actions/workflows/windows.yml)

Проект написан на **C++17** с Win32 Raw Input, Qt Widgets и LunaSVG. Понадобятся Visual Studio с компонентами C++ для рабочего стола, Windows SDK, CMake, Python 3.10+ и Qt 6.10.2 для MSVC x64. Для последнего шага нужны PowerShell 7 и Inno Setup 6.7.3. Подставьте свои пути к Qt и библиотекам MSVC.

```powershell
$qt = "C:/Qt/6.10.2/msvc2022_64"
cmake -S . -B build -A x64 "-DCMAKE_PREFIX_PATH=$qt" -DBREEZE_CHECK_MOTION=ON
cmake --build build --config Release --parallel
./build/Release/check_motion.exe art/default/default.svg
python deploy.py $qt build/Release "PATH_TO_X64_CRT"
python -X utf8 package_release.py dist
./build_setup.ps1 -Compiler "C:/Program Files (x86)/Inno Setup 6/ISCC.exe"
```

[GitHub Actions](.github/workflows/windows.yml) автоматически находит библиотеки MSVC. Тесты воспроизводят движения мыши и проверяют отрисовку SVG вне экрана на частотах 160 и 1000 Гц. Фактическая частота кадров зависит от монитора и компьютера. При отправке тега, совпадающего с версией приложения, например `v1.3.0`, публикуются установщик, архивы и контрольные суммы SHA-256.

## Лицензия и авторы

Собственный код и значки Kascade доступны по [GPL-3.0-only](LICENSE). У сторонних материалов сохраняются свои лицензии. См. [авторов курсоров](themes/ATTRIBUTION.txt), [Qt](Qt-LGPL.txt), [LunaSVG](lunasvg/LICENSE) и [PlutoVG](lunasvg/plutovg/LICENSE).

Идея распознавания жеста взята из [эффекта Shake Cursor в KWin](https://github.com/KDE/kwin/tree/v6.5.0/src/plugins/shakecursor). Kascade — независимый проект для Windows.

