# Calc

Простейший C++‑проект (шаблон), настроенный для работы с CMake и Dev Containers в VS Code.

## Структура проекта

- `src/main.cpp` — точка входа в программу.
- `CMakeLists.txt` — конфигурация сборки с помощью CMake.
- `.devcontainer/` — файлы для запуска проекта в Dev Container.
- `.gitignore`, `.dockerignore` — списки исключений для Git и Docker.

## Требования

Для сборки проекта вне Dev Container необходимо:

- CMake **3.16+**
- Компилятор C++ с поддержкой стандарта **C++17**:
  - GCC 9+ или
  - Clang 10+ или
  - MSVC 2019+
- Утилита сборки:
  - `make` (по умолчанию на Linux/macOS) или
  - `ninja` (по желанию)

> Если вы используете VS Code Dev Container, всё необходимое уже установлено внутри контейнера.

## Сборка и запуск

### Вариант 1. Сборка на хост‑системе (Linux / macOS)

```bash
# Клонируем репозиторий
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурируем проект (out-of-source сборка в папку build)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Собираем проект
cmake --build build

# Запускаем получившийся бинарный файл
./build/calc
```


### Вариант 2. Сборка на Windows (PowerShell / cmd)

```powershell
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурация (можете выбрать нужный генератор, по умолчанию Visual Studio)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Сборка (для многоконфигурационных генераторов, как Visual Studio, указываем конфигурацию)
cmake --build build --config Release

# Запуск (путь будет зависеть от генератора)
.\build\Release\calc.exe
```

### Вариант 3. Сборка внутри Dev Container (VS Code)

1. Откройте папку проекта `Calc` в VS Code.
2. Вызовите команду:
   - `Dev Containers: Reopen in Container`
3. Дождитесь поднятия контейнера.
4. Откройте встроенный терминал VS Code (Ctrl+Shift+``).
5. Выполните команды:

   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
   cmake --build build
   ./build/calc
   ```
