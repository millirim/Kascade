Kascade 1.3.0 для Windows 10/11 x64

https://github.com/millirim/Kascade
Copyright (C) 2026 millirim and Kascade contributors
Kascade is distributed under the GNU General Public License version 3.
See LICENSE, ATTRIBUTION.txt and licenses/ for third-party terms.
Source code https://github.com/millirim/Kascade/releases/tag/v1.3.0

В установщике можно включить автозапуск для своей учётной записи.
Для управления используйте раздел «Автозагрузка» в диспетчере задач.
На вкладке «Приложение» доступны проверка обновлений и автоустановка.
По умолчанию включены уведомления. Свернуть оставляет окно в трее.

Select startup in Setup and manage it from Task Manager. Under Application,
choose manual updates, notifications (default) or automatic installation.
Minimize keeps your draft in the tray. Save applies your preferences.

Для портативной версии распакуйте весь архив в одну папку. Библиотеки Qt и плагины должны
находиться рядом с программой. В разделе «Интерфейс» выберите язык,
тему и стиль. Системная тема следует за оформлением приложений Windows.
Значок в трее подстраивается под цветовой режим панели задач Windows,
а значок окна следует за темой приложения.
Системный стиль учитывает версию Windows.
Изменения видны сразу. «Сохранить» применяет их и к меню в трее.

For the portable version, extract the entire ZIP, run Kascade.exe and click the three pointers in
the system tray. Choose English under Приложение → Язык, then click Save. Appearance
offers System, Light and Dark themes and System, Windows 11 and Fusion
styles. The tray icon follows the Windows taskbar theme independently
of the app. Shake the mouse to magnify the pointer. Select a standard cursor
and a magnified theme independently, or load a matching CUR and square
SVG from Templates. Keep custom files in place after saving. Right-click
the tray icon to preview, pause or exit. Exit restores the original pointer.

Запустите Kascade.exe и быстро покачайте мышью влево-вправо или
вверх-вниз. Если продолжать движение, курсор вырастет до заданного предела.
Нажмите на значок с тремя стрелками в трее, чтобы открыть настройки.
Повторный запуск EXE тоже открывает настройки. Правой кнопкой доступны
предпросмотр эффекта, пауза и выход.

Темы и настройки

Слева выберите обычную стрелку, справа — SVG-тему при встряхивании.
Встроены KDE Breeze и Breeze Light, GNOME Adwaita, две темы в стиле macOS
и три в стиле Windows (белая, чёрная и со своим цветом). При выборе
«Windows · свой цвет» нажмите «Цвет Windows…». Посмотрите оба рисунка
в предпросмотре и нажмите «Сохранить». Там же задаются предел увеличения
и пауза. Настройки сохраняются для текущего пользователя.

«Текущая стрелка Windows» использует вашу обычную стрелку. «По базовой теме»
берёт выбранный шаблон, для системной Aero используется белая Windows,
для установленной Breeze и других неопознанных схем используется Breeze.
При выборе своей обычной стрелки шейкер временно заменяет только роль
«Основной режим». Выход из шейкера или выбор системной стрелки возвращает
исходный указатель. При увеличении программа также распознаёт текст,
ссылки, ожидание и изменение размера. Для недостающих ролей используется Breeze.

Своя пара CUR + SVG

В архиве Windows-x64 в Templates лежат восемь готовых пар. Скопируйте
нужную в постоянную папку. В настройках нажмите «Открыть CUR…» и «Открыть
SVG…», выберите оба файла и сохраните. CUR задаёт обычную стрелку и активную
точку. Квадратный SVG до 4 МБ задаёт рисунок для увеличения. Рисунки должны
иметь одинаковые пропорции и положение кончика. Настройки хранят пути к
файлам, поэтому после перемещения пары выберите файлы снова.

Программа выбирает рисунок по стандартному дескриптору курсора Windows.
Для пользовательских курсоров приложений она показывает стрелку Breeze.
Координаты горячей точки и кадры анимации заданы в данных выбранной темы.
Каждый новый размер рисуется из SVG в физических пикселях монитора.
Режим KDE использует интервал распознавания 1000 мс. Первый жест
увеличивает стрелку до 3×, последующие прибавляют по 1×. Увеличение
и уменьшение занимают по 200 мс. Пауза по умолчанию составляет 2000 мс.
В режиме «По размаху» масштаб меняется в зависимости от движения.
Предел можно задать от 1,5× до 32× с шагом 0,1×. Максимальный размер
растрового холста составляет 2048 пикселей.
https://github.com/KDE/kwin/tree/master/src/plugins/shakecursor

Программа получает события мыши через Raw Input, а частоту обновления
эффекта выбирает по монитору под курсором, до 1000 Гц. Длительность
анимации рассчитывается по счётчику высокой точности Windows.

Сборка из исходников

Понадобятся Visual Studio с компонентами C++ для рабочего стола, Windows SDK,
CMake, Python 3 и Qt 6.10.2 MSVC x64 (qtbase и qttranslations).
Укажите фактический путь к Qt и папке библиотек MSVC CRT.

  cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH=C:/Qt/6.10.2/msvc2022_64
  cmake --build build --config Release --target Kascade
  python deploy.py C:/Qt/6.10.2/msvc2022_64 build/Release PATH_TO_X64_CRT
  python package_release.py dist

Исполняемый файл появится в build/Release. Для замеров соберите отдельную
версию с -DKASCADE_PROFILE=ON. Она переключает настройки в текущем сеансе
и записывает ui-times.txt и frame-times.txt в рабочий каталог.

Qt 6.10.2, The Qt Company Ltd. and other contributors, LGPLv3.
The dynamically linked Qt libraries may be replaced with compatible builds.
See Qt-LGPL.txt and Qt-GPL.txt. Corresponding source archives are available at
https://download.qt.io/archive/qt/6.10/6.10.2/submodules/

Авторы и материалы

Курсоры Breeze создал Ken Vermette. Исходные SVG и метаданные взяты из
KDE Breeze v6.2.0. Файлы авторства и лицензий лежат в каталоге art.
https://github.com/KDE/breeze/tree/v6.2.0/cursors/Breeze/Breeze/cursors_scalable

Сведения о темах GNOME и macOS и вариантах Windows даны в ATTRIBUTION.txt
в архиве сборки и в themes/ATTRIBUTION.txt в архиве исходников.
Значок для трея создан для Kascade.
Рендеринг выполняют LunaSVG 3.5.0 и PlutoVG. Лицензии включены в каталоги
lunasvg и lunasvg/plutovg вместе с исходным кодом библиотек.
https://github.com/sammycage/lunasvg/tree/v3.5.0
