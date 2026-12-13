# Менеджер рецептов и планировщик питания

Настольное приложение на C++17 и Qt Widgets. Во вкладке «Рецепты» можно добавить блюдо с ингредиентами и посмотреть его состав. Во вкладке «План питания» можно назначить, заменить или убрать блюдо и открыть меню на выбранный день или на всю неделю. Каталог и назначения сохраняются в локальной базе SQLite.

## Сборка и запуск

Скачайте проект на GitHub через **Code → Download ZIP** и распакуйте архив. Команды сборки выполняются из папки, где лежит `CMakeLists.txt`. Для запуска приложения нужны CMake 3.24 или новее, компилятор C++17 и Qt 6 с модулями Widgets, SQL и драйвером QSQLITE.

### Windows (x64)

Установите [MSYS2](https://www.msys2.org/) и откройте **MSYS2 UCRT64** через меню «Пуск». Обновите пакеты командой `pacman -Syu`. Если терминал закроется во время обновления, снова откройте **MSYS2 UCRT64** и повторите команду.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base
```

Перейдите в папку проекта командой `cd`. Используйте прямые косые черты и заключите путь в кавычки. Например, `cd "C:/Users/User/Downloads/Aleksandr-Galkin-25945-recipe-planner-main"`. Соберите и запустите приложение в том же терминале.

```sh
cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
  "-DCMAKE_PREFIX_PATH=$(cygpath -m /ucrt64)"
cmake --build build-windows
./build-windows/recipe_planner.exe
```

### Linux (Ubuntu 24.04)

Установите пакеты и выполните команды из папки проекта в терминале графической среды Ubuntu.

```sh
sudo apt update
sudo apt install build-essential cmake qt6-base-dev libqt6sql6-sqlite
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build-linux
./build-linux/recipe_planner
```

### macOS

Для установки зависимостей через Homebrew выполните `brew install cmake qtbase`, затем соберите и откройте приложение.

```sh
cmake -S . -B build -DBUILD_TESTING=OFF -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build
open build/recipe_planner.app
```

Если Qt установлен другим способом, передайте каталог установки через `CMAKE_PREFIX_PATH`.

При первом запуске программа создаёт `recipes.sqlite` в папке данных приложения. На macOS это `~/Library/Application Support/RecipePlanner/recipes.sqlite`.

## Структура проекта

- [`src/`](src/) — код приложения. Здесь находятся [модель рецептов и меню](src/model.h), [хранилище SQLite](src/storage.cpp) и [главное окно Qt](src/main_window.cpp).
- [`tests/`](tests/) — автоматические тесты модели, базы данных и интерфейса.
- [`reports/`](reports/) — XML-отчёты с результатами тестов и покрытием кода.
- [`tools/`](tools/) — скрипт для запуска тестов и формирования отчётов.

## Документация Doxygen

Установите Doxygen и Graphviz. На Ubuntu можно использовать `sudo apt install doxygen graphviz`, на macOS с Homebrew — `brew install doxygen graphviz`.

Из папки проекта выполните `doxygen Doxyfile` и откройте `docs/html/index.html` в браузере. В разделе **Classes** есть описания модели, хранилища и главного окна. Диаграмма наследования `MenuView` находится в **Class Hierarchy**.

## Тесты

GoogleTest проверяет [модель](tests/model_test.cpp), [SQLite](tests/storage_test.cpp) и [работу окна](tests/window_test.cpp). Тесты базы используют отдельные временные файлы или базу в памяти. CTest также проверяет запуск программы и ошибки открытия папки данных.

Для сборки тестов нужен модуль Qt Test. CMake использует установленный GoogleTest или скачивает закреплённую версию при настройке. Для замера покрытия нужны Clang, `llvm-cov`, `llvm-profdata` и Python 3.9 или новее. На macOS инструменты LLVM можно использовать из Command Line Tools.

```sh
cmake -S . -B build-coverage -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build-coverage
python3 tools/report_tests.py build-coverage
```

Чтобы использовать уже скачанные исходники GoogleTest, при настройке можно передать `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/путь/к/googletest`.

## Отчёты

- [Результаты запуска тестов, XML](reports/tests.xml)
- [Покрытие кода по файлам, функциям и ветвям, XML](reports/coverage.xml)
- [Скрипт формирования отчётов](tools/report_tests.py)

В проверенной сборке на macOS прошли все 30 тестов. Покрытие исходников приложения составило 100% по функциям (50 из 50), 100% по строкам (715 из 715) и 99,15% по ветвям (117 из 118).

В [проверке параметра запуска](src/main.cpp#L25) остался непокрыт исход `false`. При обычном запуске без `--check-startup` программа ждёт, пока пользователь закроет окно. В безэкранном прогоне закрывать отдельный процесс некому, поэтому стартовые тесты используют этот параметр для автоматического закрытия. Действия в окне проверяются тестами виджетов.
