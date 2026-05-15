# Media Scanner

Приложение на C++ для Linux, которое с заданной периодичностью обходит каталог и находит мультимедийные файлы (изображения, аудио, видео). Результат сохраняется в JSON-файл `~/.media_files` или отдаётся по HTTP.

## Требования

- Linux
- CMake 3.14+
- Компилятор с поддержкой C++17 (g++ или clang++)
- pthread (обычно входит в стандартную установку)

## Сборка

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

Исполняемый файл: `build/media_scanner`

## Запуск

### Режим по умолчанию (файл `~/.media_files`)

Сканирует домашний каталог каждые 60 секунд и записывает JSON в `~/.media_files`:

```bash
./media_scanner
```

Пример содержимого:

```json
{ "audio": [ "111.mp3", "222.wav" ], "video": [ "333.mpg" ], "images": [ "444.jpeg", "555.png" ] }
```

### Настройка пути и интервала

```bash
./media_scanner --path /home/user/Music --interval 30
```

Краткие опции: `-p /path/to/dir`, `-i 30`.

### HTTP-режим (дополнительное задание)

JSON не записывается на диск, а доступен по GET-запросу:

```bash
./media_scanner --http --path $HOME --interval 10
```

Проверка:

```bash
curl http://localhost:1234/media_files
```

Смена порта:

```bash
./media_scanner --http --port 8080
```

## Поддерживаемые расширения

| Категория | Расширения |
|-----------|------------|
| audio     | mp3, wav, flac, ogg, oga, aac, m4a, wma, opus, aiff, aif |
| video     | mpg, mpeg, mp4, m4v, avi, mkv, mov, webm, wmv, flv, 3gp, ts |
| images    | jpeg, jpg, png, gif, bmp, webp, tiff, tif, svg, ico, heic, heif |

В JSON попадают только имена файлов (без полного пути), отсортированные по алфавиту.

## Справка

```bash
./media_scanner --help
```

## Структура проекта

```
.
├── CMakeLists.txt
├── README.md
└── src/
    ├── main.cpp
    ├── media_scanner.cpp / .hpp
    ├── json_builder.cpp / .hpp
    ├── http_server.cpp / .hpp
    └── media_types.hpp
```

## Остановка

Нажмите `Ctrl+C` — процесс завершается.
