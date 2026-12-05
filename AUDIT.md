# DeepNovaOS 1.3 — аудит исходной 1.2 и статус работ

## Проверенная база

Архив `DeepNovaOS-1.2-src.tar.gz`, дерево `DeepNovaOS/NovaOS`. В проекте один основной Arduino-скетч `NovaOS.ino`, общая логика и пины находятся в `nv_core.h`, расширения подключаются заголовками. Дисплей ST7735 160×128, OLED SSD1306, SPI SD, LittleFS fallback, FreeRTOS OLED task.

## Совместимость и подключение GY-521

- Цель: ESP32-S3-DevKitC-1 N8R2, 8 MB Flash + 2 MB PSRAM.
- В исходнике OLED уже назначен на SDA GPIO42 и SCL GPIO41.
- GY-521 использует те же две линии I2C; отдельные GPIO для него не требуются. RTC может оставаться на той же шине при уникальном I2C-адресе.
- MPU6050 обнаруживается по адресу 0x68 или 0x69; `WHO_AM_I` ожидается 0x68.
- Драйвер не использует INT и не меняет SPI/TFT/SD/джойстик пины.
- Для синхронизации OLED-задачи и опроса MPU6050 создан общий FreeRTOS mutex. Частота I2C выставляется 400 kHz.

## Изменения 1.3

1. `nv_motion.h`: драйвер MPU6050, фильтрация, комплементарные углы, калибровка, Motion Lab, wireframe Motion 3D, Vibration Analyzer, Gesture Engine, CSV Logger, Motion Maze.
2. `nv_core.h`: версия 1.3, общий I2C mutex, синхронизация OLED-задачи, единый запуск Wire на существующих пинах.
3. `NovaOS.ino`: новые пункты добавлены в существующие Tools и Games; старые категории и приложения сохранены.
4. `nv_web.h`: сохранение файла теперь защищает исходник через `.nvbak` и восстанавливает его при неудачной замене.
5. `nv_usb.h`: USB MSC callbacks теперь учитывают offset и частичные сектора.

## Риски исходной базы, оставленные на отдельное решение

- `LittleFS.begin(true)` может автоматически форматировать файловую систему при ошибке монтирования. Это опасно при повреждении ФС и требует отдельного интерфейса восстановления/форматирования; в этой версии поведение не менялось, чтобы не ломать fallback-хранилище.
- `CHANGES.md` исходника прямо указывает, что 1.2 не собиралась/не запускалась на целевом устройстве как законченная версия. Поэтому совместимость 1.3 не может считаться аппаратно подтверждённой до сборки и проверки на плате.
- Конкретные платы GY-521 отличаются схемой питания. Перед подключением нужно проверить маркировку/схему своего модуля; не подавать 5 В на линии GPIO ESP32-S3.

## Проверки, выполненные в рабочей среде

- Исходная структура и ключевые места включения/меню/I2C/SD просмотрены.
- `nv_motion.h` прошёл синтаксическую проверку `clang++ -std=c++17 -fsyntax-only` на минимальных заглушках API.
- Изменённые функции USB MSC прошли отдельную синтаксическую проверку `clang++`.
- `arduino-cli` и PlatformIO в рабочей среде отсутствуют; полная компиляция Arduino-ESP32 и тест на железе не выполнялись.

## Что проверить после прошивки

1. OLED и RTC продолжают работать одновременно с GY-521.
2. Motion Lab находит MPU6050; калибровка выполняется на неподвижном устройстве, лежащем ровно.
3. Roll/Pitch и 3D-куб реагируют на наклон без рывков.
4. Vibration реагирует на встряхивание; Gestures различает встряхивание и наклоны.
5. Motion Logger создаёт `/nova/motion.csv` на SD и во внутренней FS, но не пишет, пока SD экспортируется USB MSC.
6. Все исходные меню, игры, Wi-Fi, файлы и USB MSC проходят регрессионную проверку.


## Input controls update
The previous build combined four digital direction buttons with the analog stick. The revised layout uses the analog stick for directional navigation and reassigns the former digital direction pins as A/B/X/Y. Existing app-facing navigation and confirm/cancel fields remain unchanged. X/Y are newly exposed as edge and held states. Hardware validation is still required; this source edit does not establish that the user's particular button wiring matches these GPIO assignments.


## 1.4 implementation notes

- Added four games/demos and two MPU6050 utilities in `NovaOS/nv_arcade.h`.
- Portrait home UI draws directly to the ST7735 in 128×160 orientation. Legacy apps retain the 160×128 sprite pipeline and are run in landscape; orientation is restored when returning Home.
- UI Studio settings are stored in a separate Preferences namespace so the original `Cfg` layout and older settings blob remain compatible.
- `NOVA_UI` serial commands are line-based and ignored while binary Serial Mirror is active.
- `nv_arcade.h` passed a standalone C++17 syntax-only test with minimal stubs. `Studio/DeepNovaStudio.py` passed Python bytecode syntax compilation. This does not replace the full Arduino-ESP32 build or physical display/MPU tests.


## 1.5 stream implementation notes
- Added DNFR v1 packet receiver in `NovaOS/nv_core.h`; it is separate from the legacy Serial Mirror and the `NOVA_UI` tuning protocol.
- Added `Linux/deepnova_stream.py` and Mint installation instructions. This is a user-space capture client, not a Linux kernel driver.
- Full Arduino-ESP32 compilation and physical throughput/display testing still need to be performed on the target ESP32-S3 board.


## UI 1.6 review
- Appearance preferences use a separate NVS namespace (`novaui`); the existing `Cfg` binary layout is unchanged.
- UI Studio settings are range-clamped when loaded or received over serial.
- Landscape home navigation follows the configured 2/3-column layout.
- Wallpaper rendering is deterministic and uses fixed primitive drawing; no per-frame heap allocation is introduced.
- Portrait and landscape home screens both honor style and wallpaper settings. Legacy apps remain landscape-only as documented.
