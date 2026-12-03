# Wrong Floor

Хоррор от первого лица в духе Backrooms на **C++17 и Ogre3D**.

![Начало игры — прибытие в лифте](docs/screenshots/title.png)

Лифт привёз тебя не на тот этаж. Найди три предохранителя, восстанови питание
щитка в кабине и нажми кнопку, чтобы выбраться. Нести можно только один
предохранитель за раз.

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

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build pkg-config curl \
  libfreetype-dev libsdl2-dev libgl1-mesa-dev libglu1-mesa-dev \
  libxrandr-dev libzzip-dev libpugixml-dev
```

```bash
./scripts/build-ogre.sh
./scripts/build.sh
cd build
./wrong_floor
```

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


## Ресурсы

Готовые модели: [Wendigo — DannyAg](assets/models/wendigo/CREDITS.txt),
[Bacteria — Roman Trace](assets/models/bacteria/CREDITS.txt),
[стул Poly Haven и защитный костюм Evanbl](assets/models/props/CREDITS.txt),
[предохранитель](assets/models/fuse/CREDITS.txt).
Остальные ресурсы: [Smiler](assets/textures/smiler/CREDITS.txt),
[обои](assets/textures/backrooms/CREDITS.txt),
[шрифт DejaVu Sans](assets/fonts/LICENSE-DejaVu.txt).
