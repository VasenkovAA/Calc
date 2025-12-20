# Calc

Учебный C++‑проект, демонстрирующий:

- консольный калькулятор с разбором выражений (`+ - * / ( )`);
- HTTP Calculator Server (удалённые вычисления по JSON поверх HTTP);
- простой HTTP Echo Server на сокетах (артефакт Level 5);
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

## 2. HTTP Calculator Server

Бинарник: `http_calc_server` (или `http_calc_server.exe` на Windows)  
Файл: `src/http_calc_server.cpp`

Сервер:

- слушает порт **8080** на всех интерфейсах (`0.0.0.0`);
- принимает HTTP‑запросы (обычно `POST /`) с JSON в теле;
- умеет:
  - эхо‑команды: `{ "cmd": "echo" }` → `{ "res": "echo" }`;
  - вычисление выражения: `{ "exp": "2 + 2 * 3" }` → `{ "res": 8 }`;
- в случае ошибок возвращает HTTP 400 с JSON `{ "error": "описание ошибки" }`.

### 2.1. Протокол

- URL: `http://<host>:8080/`
- Метод: `POST`
- Заголовки: рекомендуемый `Content-Type: application/json`
- Тело: JSON‑объект одного из видов:

1) Эхо‑команда:

```json
{ "cmd": "echo" }
```

Ответ:

```json
{ "res": "echo" }
```

2) Выражение:

```json
{ "exp": "2 + 2 * 3" }
```

Ответ:

```json
{ "res": 8 }
```

Выражения разбираются тем же парсером, что и в консольном калькуляторе (`+ - * / ( )`, унарный `+`/`-`, вещественные числа).

### 2.2. Примеры запросов (curl)

Эхо:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "cmd": "echo" }'
```

Ответ:

```json
{ "res": "echo" }
```

Вычисление:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "(1 + 2) * 3 - 4 / 2" }'
```

Ответ:

```json
{ "res": 7 }
```

Ошибка (деление на ноль):

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 / 0" }'
```

Ответ (код 400):

```json
{ "error": "Деление на ноль" }
```

---

## 3. HTTP Echo сервер (Level 5)

Бинарник: `echo_server` (или `echo_server.exe` на Windows)  
Файл: `src/echo_server.cpp`

Сервер:

- слушает порт **8080** на `0.0.0.0`;
- принимает HTTP‑запрос;
- возвращает ответ `200 OK`, где в теле содержит текст полученного HTTP‑запроса (сырое эхо).

Используется как тренировочный пример и для сравнения с `http_calc_server`.

---

## 4. Структура проекта

- `src/calculator.cpp` — интерактивный консольный калькулятор.
- `src/http_calc_server.cpp` — HTTP Calculator Server (удалённые вычисления).
- `src/echo_server.cpp` — HTTP Echo сервер.
- `CMakeLists.txt` — конфигурация сборки с помощью CMake, собирает три бинарника: `calc`, `http_calc_server`, `echo_server`.
- `.devcontainer/`:
  - `Dockerfile` — общий Docker‑образ для разработки и запуска HTTP Calculator Server.
  - `devcontainer.json` — конфигурация VS Code Dev Containers.
- `.gitignore`, `.dockerignore` — списки исключений для Git и Docker.

---

## 5. Требования (для сборки без Docker/Dev Container)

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

## 6. Сборка и запуск без Docker

### 6.1. Linux / macOS

```bash
# Клонируем репозиторий
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурируем проект (out-of-source сборка в папку build)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Собираем все цели (calc, http_calc_server, echo_server)
cmake --build build
```

Запуск калькулятора:

```bash
./build/calc
```

Запуск HTTP Calculator Server:

```bash
./build/http_calc_server
```

Проверка сервера:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 + 2" }'
```

(Опционально) запуск HTTP Echo сервера:

```bash
./build/echo_server
```

---

### 6.2. Windows (PowerShell / cmd)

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

Запуск HTTP Calculator Server:

```powershell
.\build\Release\http_calc_server.exe
```

Проверка сервера (PowerShell):

```powershell
curl -v http://localhost:8080/ `
  -H "Content-Type: application/json" `
  -Method POST `
  -Body '{ "exp": "2 + 2" }'
```

(Опционально) запуск HTTP Echo сервера:

```powershell
.\build\Release\echo_server.exe
```

---

## 7. Запуск в Docker (общий контейнер для разработки и продакшена)

Для Docker используется один и тот же Dockerfile из папки `.devcontainer/`.  
Образ:

- в «боевом» режиме — запускает `http_calc_server`;
- в режиме Dev Container — служит полноценным окружением разработки (CMake, gcc/g++, gdb, valgrind и т.д.).

### 7.1. Сборка Docker‑образа

Из корня проекта:

```bash
docker build -f .devcontainer/Dockerfile -t http-calc .
```

(В Dockerfile должна быть сборка цели `http_calc_server` и `CMD ["./build/http_calc_server"]`.)

### 7.2. Запуск контейнера как HTTP Calculator Server

```bash
docker run --rm -p 8080:8080 http-calc
```

Контейнер автоматически запустит `http_calc_server` и будет слушать порт 8080.

Проверка с хоста:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 + 2 * 3" }'
```

Ответ:

```json
{ "res": 8 }
```

Эхо‑запрос:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "cmd": "echo" }'
```

Ответ:

```json
{ "res": "echo" }
```

> Для интерактивной разработки внутри контейнера можно переопределить команду запуска:

```bash
docker run -it --rm http-calc /bin/bash
# внутри контейнера:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/calc
```

---

## 8. Запуск внутри Dev Container (VS Code)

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

7. Запустите HTTP Calculator Server:

   ```bash
   ./build/http_calc_server
   ```

8. С хоста (порт 8080 проброшен через настройки Dev Container) можно проверить сервер:

   ```bash
   curl -v http://localhost:8080/ \
     -H "Content-Type: application/json" \
     -d '{ "cmd": "echo" }'
   ```

