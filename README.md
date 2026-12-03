# Wrong Floor

Хоррор от первого лица в духе Backrooms на **C++17 и Ogre3D**.

![Начало игры — прибытие в лифте](docs/screenshots/title.png)

Лифт привёз тебя не на тот этаж. Найди три предохранителя, восстанови питание
щитка в кабине и нажми кнопку, чтобы выбраться. Нести можно только один
предохранитель за раз.

В коридорах бродят вендиго и Bacteria: оба преследуют игрока и ищут его после
потери из виду. У каждой сущности свои анимации движения и поимки.
Среди тел в защитных костюмах и брошенных стульев иногда гаснут лампы —
в темноте появляется улыбка.
Бег расходует выносливость: полного запаса хватает примерно на шесть секунд.
Расположение предохранителей меняется при каждом новом прохождении.

На уровне шесть тел со следами нападения. Лампы расставляются случайно при запуске.
Часть тел лежит на полу, часть сидит
у стен или на стульях.

## Скриншоты

| Вендиго | Bacteria |
| --- | --- |
| ![Вендиго](docs/screenshots/wendigo.png) | ![Bacteria](docs/screenshots/bacteria.png) |

| Тело на полу | У стены | На стуле |
| --- | --- | --- |
| ![На полу](docs/screenshots/body-floor.png) | ![У стены](docs/screenshots/body-wall.png) | ![На стуле](docs/screenshots/body-chair.png) |

| Стул | Улыбка при отключении света |
| --- | --- |
| ![Стул](docs/screenshots/chair.png) | ![Smiler](docs/screenshots/smiler.png) |

## Сборка и запуск

Проверено на **Ubuntu 24.04**. Для запуска нужен графический сеанс с поддержкой OpenGL.

Установи зависимости:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config curl \
  libfreetype-dev libsdl2-dev libgl1-mesa-dev libglu1-mesa-dev \
  libxrandr-dev libzzip-dev libpugixml-dev
```

Из корня проекта:

```bash
./scripts/build-ogre.sh
./scripts/build.sh
cd build
./wrong_floor
```

Ogre 14.6.4 собирается из исходников один раз. После изменения кода достаточно
повторить `./scripts/build.sh` из корня проекта. Запускай игру из папки `build`.

## Управление

| Клавиши | Действие |
| --- | --- |
| W / A / S / D | Движение |
| Мышь | Обзор |
| Удерживать Shift | Бег |
| E | Поднять предохранитель, установить его в щиток или нажать кнопку лифта |
| Удерживать Alt | Освободить курсор |
| R | Новая попытка после проигрыша или победы |
| Esc | Выход |

## Архитектура

Абстрактный `GameObject` хранит положение и задаёт общий интерфейс объектов.
`Chair`, `Body` и `Fuse` наследуют его; окружение хранит декорации через
`std::unique_ptr<GameObject>` и использует виртуальные методы для коллизий.
Состояние предохранителя закрыто внутри `Fuse`, переходами управляют его методы.
Логика игры не зависит от Ogre, отрисовка находится в `src/graphics`.

## Ресурсы

Готовые модели: [Wendigo — DannyAg](assets/models/wendigo/CREDITS.txt),
[Bacteria — Roman Trace](assets/models/bacteria/CREDITS.txt),
[стул Poly Haven и защитный костюм Evanbl](assets/models/props/CREDITS.txt),
[предохранитель](assets/models/fuse/CREDITS.txt).
Остальные ресурсы: [Smiler](assets/textures/smiler/CREDITS.txt),
[обои](assets/textures/backrooms/CREDITS.txt),
[шрифт DejaVu Sans](assets/fonts/LICENSE-DejaVu.txt).
