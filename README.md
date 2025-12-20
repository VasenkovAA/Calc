```markdown
# Calc

Учебный C++‑проект, демонстрирующий:

- консольный калькулятор с разбором выражений (`+ - * / ( )`);
- простой HTTP Echo Server на сокетах;
- сборку с помощью CMake;
- запуск в Docker;
- использование VS Code Dev Containers одним и тем же Docker‑образом, как для разработки, так и для «боевого» запуска HTTP‑сервера.

---

## 1. Консольный калькулятор

Бинарник: `calc` (или `calc.exe` на Windows)  
Файл: `src/calculator.cpp`

Поддерживает:

- операции: `+ - * /`;
- скобки: `(` и `)`;
- приоритет операторов (`*` и `/` выше, чем `+` и `-`);
- унарный плюс/минус: `-5`, `+(2+3)`, `-(-1+2)`;
- вещественные числа формата `3.14`, `0.5`.

Используется рекурсивный спускающийся парсер.

Пример работы:

```text
Простой C++ калькулятор (+ - * /, скобки). Вводите по одному выражению в строке, Ctrl+D/Ctrl+Z для выхода.
> 1 + 2 * 3
= 7
> (1 + 2) * 3
= 9
> -5 + 10 / (3 - 1)
= 0
> 3.5 * (2 - 0.5)
= 5.25
```

---

## 2. HTTP Echo сервер

Бинарник: `echo_server` (или `echo_server.exe` на Windows)  
Файл: `src/echo_server.cpp`

Сервер:

- слушает порт **8080** на всех интерфейсах (`0.0.0.0`);
- принимает HTTP‑запрос;
- возвращает ответ `200 OK`, где в теле содержит текст полученного HTTP‑запроса.

Пример запроса:

```bash
curl -v http://localhost:8080/ -X POST -d "Hello from curl"
```

Пример тела ответа:

```text
Echoed request:

POST / HTTP/1.1
Host: localhost:8080
User-Agent: curl/...
Accept: */*
Content-Length: 16
Content-Type: application/x-www-form-urlencoded

Hello from curl
```

Можно также использовать Postman:

- Method: `POST`
- URL: `http://localhost:8080/`
- Body → raw → Text → любой текст → `Send`.

---

## 3. Структура проекта

- `src/calculator.cpp` — интерактивный консольный калькулятор.
- `src/echo_server.cpp` — HTTP Echo сервер.
- `CMakeLists.txt` — конфигурация сборки с помощью CMake, собирает два бинарника: `calc` и `echo_server`.
- `.devcontainer/`:
  - `Dockerfile` — общий Docker‑образ для разработки и запуска HTTP‑сервера.
  - `devcontainer.json` — конфигурация VS Code Dev Containers.
- `.gitignore`, `.dockerignore` — списки исключений для Git и Docker.

---

## 4. Требования (для сборки без Docker/Dev Container)

Для сборки проекта на хост‑системе необходимо:

- CMake **3.16+**
- Компилятор C++ с поддержкой стандарта **C++17**:
  - GCC 9+ или
  - Clang 10+ или
  - MSVC 2019+
- Утилита сборки:
  - `make` (по умолчанию на Linux/macOS) или
  - `ninja` (по желанию)

> Если вы используете VS Code Dev Container, всё необходимое уже установлено внутри контейнера.

---

## 5. Сборка и запуск без Docker

### 5.1. Linux / macOS

```bash
# Клонируем репозиторий
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурируем проект (out-of-source сборка в папку build)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Собираем все цели (calc и echo_server)
cmake --build build
```

Запуск калькулятора:

```bash
./build/calc
```

Запуск HTTP Echo сервера:

```bash
./build/echo_server
```

Проверка сервера:

```bash
curl -v http://localhost:8080/ -X POST -d "Hello from host"
```

---

### 5.2. Windows (PowerShell / cmd)

```powershell
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурация (по умолчанию - генератор Visual Studio)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Сборка (для многоконфигурационных генераторов указываем конфигурацию)
cmake --build build --config Release
```

Запуск калькулятора:

```powershell
.\build\Release\calc.exe
```

Запуск HTTP Echo сервера:

```powershell
.\build\Release\echo_server.exe
```

Проверка сервера (PowerShell):

```powershell
curl -v http://localhost:8080/ -Method POST -Body "Hello from Windows"
```

(или через Postman по адресу `http://localhost:8080/`.)

---

## 6. Запуск в Docker (общий контейнер для разработки и продакшена)

Для Docker используется один и тот же Dockerfile из папки `.devcontainer/`.  
Образ:

- в «боевом» режиме — сразу запускает `echo_server`;
- в режиме Dev Container — служит полноценным окружением разработки (CMake, gcc/g++, gdb, valgrind и т.д.).

### 6.1. Сборка Docker‑образа

Из корня проекта:

```bash
docker build -f .devcontainer/Dockerfile -t calc-echo .
```

### 6.2. Запуск контейнера как HTTP Echo сервера

```bash
docker run --rm -p 8080:8080 calc-echo
```

Контейнер автоматически запустит `echo_server` и будет слушать порт 8080.

Проверка с хоста:

```bash
curl -v http://localhost:8080/ -X POST -d "Hello from Docker"
```

> Образ по умолчанию ориентирован на запуск HTTP Echo сервера.  
> Для работы с калькулятором в контейнере удобнее использовать Dev Container (см. ниже) или переопределить команду:

```bash
docker run -it --rm calc-echo /bin/bash
# внутри контейнера:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target calc
./build/calc
```

---

## 7. Запуск внутри Dev Container (VS Code)

Dev Container использует тот же Dockerfile, что и «боевой» контейнер.

1. Откройте папку проекта `Calc` в VS Code.
2. Вызовите команду:
   - `Dev Containers: Reopen in Container`
3. Дождитесь сборки и запуска контейнера.
4. Откройте встроенный терминал VS Code (Ctrl+Shift+``) — вы будете в директории `/app`.
5. Соберите проект (если хотите пересобрать в Debug):

   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
   cmake --build build
   ```

6. Запустите калькулятор:

   ```bash
   ./build/calc
   ```

7. При необходимости запустите HTTP Echo сервер:

   ```bash
   ./build/echo_server
   ```

8. С хоста (порт 8080 проброшен через настройки Dev Container) можно проверить сервер:

   ```bash
   curl -v http://localhost:8080/ -X POST -d "Hello from Dev Container"
   ```

