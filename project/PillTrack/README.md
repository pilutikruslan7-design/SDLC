# PillTrack — исходный код

Настольное приложение для Windows 10/11 на C++17 и Win32 API (ADR-0001).

## Сборка (MinGW-w64)

```
mkdir build
windres res/app.rc -O coff -o build/app.res
g++ -std=c++17 -Wall -Wextra -O2 -s -DUNICODE -D_UNICODE -Iinclude src/*.cpp build/app.res -o build/PillTrack.exe -municode -mwindows -static -lcomctl32 -lgdi32 -lole32 -lshell32 -luuid -ladvapi32
```

Или через CMake:

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

## Тесты

```
g++ -std=c++17 -DUNICODE -D_UNICODE -Iinclude src/DateTime.cpp src/Models.cpp src/Schedule.cpp src/PillRepository.cpp src/FileStorage.cpp tests/test_core.cpp -o build/pill_tests.exe -lole32 -lshell32 -luuid
build/pill_tests.exe
```

## Запуск

`PillTrack.exe` — обычный запуск; `--tray` — запуск свёрнутым в область уведомлений; `--data <папка>` — другой каталог данных (по умолчанию `%LOCALAPPDATA%\PillTrack`).

## Состав

| Каталог | Содержимое |
|---|---|
| include, src | Модули: DateTime, Models, Schedule, PillRepository, FileStorage (логика, библиотека pillcore), Theme, Dialogs, MainWindow (окна), Platform (трей и автозапуск) |
| res | Значок, манифест, ресурсы версии |
| tests | Модульные тесты логики |
