# DeepNovaOS: что добавлено и изменено

## 1.3 (MPU6050 / motion suite)

- Добавлен драйвер GY-521 / MPU6050: поиск адреса `0x68`/`0x69`, настройка диапазонов ±2g и ±250°/с, фильтрация показаний, комплементарная оценка roll/pitch и калибровка смещений.
- Добавлен общий mutex I2C для OLED-задачи и датчика на GPIO42 SDA / GPIO41 SCL.
- Tools: Motion Lab, Motion 3D (проекционный wireframe-куб), Vibration Analyzer, Gesture Engine, Motion Logger (CSV, 10 Гц).
- Games: Motion Maze — управление движением устройства.
- Лог пишется в `/nova/motion.csv`; при отсутствии SD используется текущая VFS/LittleFS. Запись запрещена, когда SD принадлежит USB MSC.
- Исправлено сохранение Web files: оригинал сначала переносится в `.nvbak`, при неудаче установки нового файла выполняется восстановление.
- Исправлена обработка частичных USB MSC read/write: callbacks учитывают `offset` и не отбрасывают неполные сектора.
- Сохранены существующие приложения и пины платы ESP32-S3-DevKitC-1 N8R2.

### Результаты аудита исходника 1.2

- `nv_web.h`: прежняя реализация удаляла целевой файл до `rename()` временного файла. При сбое rename оригинал терялся. Исправлено через резервное имя `.nvbak` и попытку отката.
- `nv_usb.h`: callbacks USB MSC игнорировали параметр `offset` и отбрасывали остаток размера меньше сектора. Исправлено чтением/модификацией сектора для частичных операций.
- `nv_core.h`: `LittleFS.begin(true)` разрешает автоматическое форматирование при ошибке монтирования. Это потенциально уничтожает данные при повреждении ФС; поведение оставлено без изменения в этой итерации, поскольку нужен отдельный UX восстановления/форматирования.
- `CHANGES.md` исходника подтверждает, что версия 1.2 не проходила проверку на устройстве; поэтому её работоспособность не принимается как доказанная.

**Статус проверки:** исходный архив 1.2 изучен. В текущей среде `arduino-cli` не обнаружен, поэтому аппаратная сборка и проверка на плате не заявляются. Перед прошивкой требуется компиляция указанной в README конфигурацией Arduino-ESP32 3.x и тест на реальном GY-521. Версия 1.2 в CHANGES прямо помечена как не проверенная на устройстве.

## 1.3 (MPU6050 / motion suite)

- Добавлен драйвер GY-521 / MPU6050: поиск адреса `0x68`/`0x69`, настройка диапазонов ±2g и ±250°/с, фильтрация показаний, комплементарная оценка roll/pitch и калибровка смещений.
- Добавлен общий mutex I2C для OLED-задачи и датчика на GPIO42 SDA / GPIO41 SCL.
- Tools: Motion Lab, Motion 3D (проекционный wireframe-куб), Vibration Analyzer, Gesture Engine, Motion Logger (CSV, 10 Гц).
- Games: Motion Maze — управление движением устройства.
- Лог пишется в `/nova/motion.csv`; при отсутствии SD используется текущая VFS/LittleFS. Запись запрещена, когда SD принадлежит USB MSC.
- Исправлено сохранение Web files: оригинал сначала переносится в `.nvbak`, при неудаче установки нового файла выполняется восстановление.
- Исправлена обработка частичных USB MSC read/write: callbacks учитывают `offset` и не отбрасывают неполные сектора.
- Сохранены существующие приложения и пины платы ESP32-S3-DevKitC-1 N8R2.

### Результаты аудита исходника 1.2

- `nv_web.h`: прежняя реализация удаляла целевой файл до `rename()` временного файла. При сбое rename оригинал терялся. Исправлено через резервное имя `.nvbak` и попытку отката.
- `nv_usb.h`: callbacks USB MSC игнорировали параметр `offset` и отбрасывали остаток размера меньше сектора. Исправлено чтением/модификацией сектора для частичных операций.
- `nv_core.h`: `LittleFS.begin(true)` разрешает автоматическое форматирование при ошибке монтирования. Это потенциально уничтожает данные при повреждении ФС; поведение оставлено без изменения в этой итерации, поскольку нужен отдельный UX восстановления/форматирования.
- `CHANGES.md` исходника подтверждает, что версия 1.2 не проходила проверку на устройстве; поэтому её работоспособность не принимается как доказанная.

**Статус проверки:** исходный архив 1.2 изучен. В текущей среде `arduino-cli` не обнаружен, поэтому аппаратная сборка и проверка на плате не заявляются. Перед прошивкой требуется компиляция указанной в README конфигурацией Arduino-ESP32 3.x и тест на реальном GY-521. Версия 1.2 в CHANGES прямо помечена как не проверенная на устройстве.

## 1.2 (правки после восстановления из бэкапа)

Не собиралось и не запускалось на устройстве: синтаксис нового `nv_nova2.h` проверен на заглушках. При первой сборке смотри ошибки компилятора.
Структура `Cfg` выросла, поэтому после прошивки настройки один раз сбросятся к умолчаниям.

- **Темы** (Settings > Theme): Midnight, Matrix, Cyberpunk, Ocean, Terminal, Light, Mono. Акцент выбирается отдельно.
- **Загрузка в стиле Linux** (Settings > Boot): лог с реальными данными (CPU, flash, PSRAM, heap, SD, тема), `nova login: root`.
- **PIN-замок** (Settings > PIN lock, System > Lock now): 4 цифры, хранится хэш с солью по MAC, после 3 ошибок растущая пауза (до 60 с),
  счётчик переживает перезагрузку. Сброс настроек просит PIN. Это защита от случайного доступа, не от перепрошивки.
- **Auto WiFi+NTP**: подключение к сохранённой сети и SNTP при старте без ожидания.
- **NTP**: раньше после ручной установки часов всегда писал «Time synced». Теперь часы на время ожидания обнуляются и при неудаче возвращаются.
- **WiFi**: освобождаются результаты сканирования (`scanDelete`).
- **Новое**: TCP ping (Network), Hex view, Pomodoro (Tools), Racer, Stack (Games), Lock now (System).
- **Lava**: считается только при движении шаров, горизонтальные серии одного цвета рисуются одним `fillRect`, колоночная часть считается раз в кадр.
- **SD больше не обязательна**: без карты файлы лежат во внутренней флешке (LittleFS, раздел `spiffs`, около 1.5 МБ). Все приложения работают как раньше. «Remount SD» в System подхватывает карту, вставленную после загрузки. Исключение: «USB drive» работает только с настоящей картой.
- Версия `1.2`.

База: `src/NovaOS_improved/NovaOS` (исходный `NovaOS.zip` не менялся).
Рабочая копия: `src/DeepNovaOS/NovaOS`. Прошивка собрана `arduino-cli` 1.2.0,
ядро `esp32` 3.3.7, FQBN `esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default,PSRAM=enabled,FlashSize=8M,PartitionScheme=default_8MB`.

Версия прошивки поднята до `1.1` (`NOVA_VER` в `nv_core.h`).

## Новые файлы

- `nv_xgames.h` — 11 игр.
- `nv_xtools.h` — 9 инструментов.
- `nv_xdemos.h` — 8 демо.
- Все три включаются из `NovaOS.ino` и регистрируются в таблицах `TOOLS/GAMES/DEMOS`.

## Игры (nv_xgames.h)

| Приложение | Что делает | Счёт |
|---|---|---|
| Mines | сапёр 10x8, 12 мин, заливка нулей, попадание в мину — конец | открытые клетки |
| Sokoban | 3 уровня, ящики и цели, `ok` — рестарт уровня | 1 за уровень |
| Asteroids | корабль, вращение, тяга, выстрелы, астероиды, 3 жизни | 10 за попадание |
| Invaders | 6x4 пришельца, строй ходит, они стреляют, 3 жизни | 10 за пришельца + 20 за жизнь |
| Frogger | дорога и река, машины и брёвна, 3 жизни | 10 за каждый финиш |
| Dino | бег, прыжок `ok`, ускорение кактусов | +1 за кактус |
| Memory | 16 карт, 8 пар, ходы, `down+up` — перемешать | число ходов |
| Connect 4 | 7x6 против простого ИИ (выигрыш/блок/центр) | 100/40/0 |
| Maze | генерация лабиринта алгоритмом с возвратом, 20x12 | шаги |
| Tron | световые циклы против ИИ на поле 40x24 | такты/25 за победу |
| Whack | 3x3, крот, таймер 30 секунд | 10 за удар |

## Инструменты (nv_xtools.h)

| Приложение | Что делает |
|---|---|
| Editor | полноценный редактор: список строк, `Insert/Edit/Delete/Save`, авто-сохранение при выходе. Файлы в `/nova/notes` или другой папке |
| Pixel art | сетка 32x32, палитра 16 цветов, сохранение в `/nova/art.raw`, загрузка при старте |
| Graphs | график в реальном времени: куча, PSRAM, батарея, МГц, RSSI. `ok` — пауза |
| DevCalc | 32-битный калькулятор: HEX/DEC/OCT/BIN, битовая сетка, переключение бит, AND/OR/XOR/ADD/SUB/SHL/SHR/SET/NOT (длинное нажатие + вверх) |
| Shell | консоль по SD: `ls cd pwd cat rm mkdir rmdir mv cp touch echo df free uptime date clear reboot help`, журнал в `/nova/logs.txt` |
| Monitor | мониторинг ресурсов: куча, PSRAM, МГц, температура, батарея, аптайм, искра-график кучи, логирование на SD (`ok`) |
| Logs | просмотр/тест/очистка `/nova/logs.txt` |
| Base64 | кодирование/расшифровка текста, сохранение результата |
| Find files | поиск по именам на SD (до 800 файлов), открытие найденного |

## Демо (nv_xdemos.h)

Fireworks (частицы), Tunnel (перспективный тоннель), Fire (огненный эффект),
Lava (метаболлы), Radar (развёртка), Spiro (спирограф), Julia (фрактал с анимацией),
Scroller (синус-бегущая строка).

## Правки

- `NovaOS.ino`: подключены три новых заголовка, таблицы `TOOLS/GAMES/DEMOS` расширены (22 / 20 / 13 пунктов).
- `nv_core.h`: `NOVA_VER` = `1.1`.
- Совместимость с улучшенной проверкой `nvPresent()` по хэшу кадра: все новые приложения вызывают `blockHeld()` при входе и рисуют через `sprite` + `nvPresent()`.
- Запись на SD (пиксель-арт, логи, shell) не выполняется, пока карта принадлежит USB-хосту (`sdHostOwned`).

## Что проверить на устройстве

- Меню прокручивается: в Tools/Games/Demos больше 9 пунктов.
- Игры: управление джойстиком и кнопками, конец игры и повтор.
- Editor: создать/править/удалить строки, сохранить, открыть снова.
- Pixel art: рисунок сохраняется и подхватывается после перезапуска.
- Graphs/Monitor: цифры меняются, логи пишутся на карту.
- Shell: `ls`, `cd`, `df`, `free`.
- Демо: плавность (особенно Lava/Julia — при лагах это ожидаемо для 240 МГц без PSRAM-буферов).


## Input update — gamepad layout
- Analog stick is now the sole directional navigation source (with repeat while held).
- Existing four digital direction-button GPIOs were reassigned: A=GPIO16, B=GPIO6, X=GPIO7, Y=GPIO2.
- A confirms, B cancels/goes back; X/Y are exposed as one-frame and held-state inputs for app/game actions.
- Stick click remains backward-compatible: short click confirms, 450 ms hold goes back.
- Existing application input API (`up/down/left/right/ok/back`) remains intact.


## 1.4 (Arcade & Studio)

- Добавлен `nv_arcade.h`: 3D Dungeon (raycasting), Star Pilot 3D (перспективный туннель), Neon Runner (перспективный раннер), Gravity Lab (гравитационная песочница).
- Добавлены Electronic Level и G-Meter для MPU6050.
- Добавлен вертикальный домашний экран 128×160 с двухколоночной сеткой. Старые приложения остаются в ландшафтном 160×128 режиме и возвращаются к выбранной ориентации Home после выхода.
- Добавлены настройки размера плиток, интервалов и высоты строк меню; значения хранятся отдельно в NVS namespace `novaui`, не меняя бинарную структуру старого `Cfg`.
- Добавлен USB CDC протокол `NOVA_UI` для чтения и live-настройки яркости, темы, акцента, смещений панели, инверсии, RGB/BGR, ориентации и геометрии меню.
- Добавлен `Studio/DeepNovaStudio.py` — desktop GUI на Tkinter + pyserial с COM-портом, live sliders и предпросмотром.

### Ограничения проверки 1.4

- Синтаксис `nv_arcade.h` проверен отдельно компилятором C++17 на заглушках API; Python Studio прошёл `py_compile`.
- Полная сборка Arduino-ESP32 и тесты на целевой плате не выполнялись в этой среде: Arduino CLI / PlatformIO отсутствуют.
- Portrait Mode намеренно относится к домашнему экрану. Старые приложения используют жёстко заданные координаты 160×128, поэтому они временно переключаются в landscape. Полная портретная переработка каждого старого приложения — отдельная большая задача.
- Studio использует USB CDC Serial на 115200 baud. Serial Mirror необходимо выключить до подключения.

## 1.5 — DeepNova Display Stream
- Added independent DNFR v1 USB frame receiver in firmware: 160x128 RGB565, per-row CRC-16/CCITT-FALSE, complete-frame validation/commit, and binary stop control.
- Added Linux Mint desktop capture client (`Linux/deepnova_stream.py`) with monitor selection, FPS limit, fit/fill/stretch, rotation, preview, and USB connection controls.
- Added Linux Mint installer and dependency/readme files.
- Kept legacy Serial Mirror and DeepNova Studio UI-tuning protocol separate from the new stream mode.


## 1.6 — UI Studio
- Added on-device Tools → UI Studio for live appearance customization.
- Added three home/menu styles, four wallpaper patterns, 2/3-column landscape layout, corner radius, clock/battery visibility, and selection pulse toggle.
- Extended NOVA_UI serial protocol and DeepNova Studio controls.
- Persisted new appearance values in separate `novaui` Preferences namespace to preserve legacy `Cfg` layout.
