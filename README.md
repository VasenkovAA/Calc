```markdown
# Calc

Учебный C++‑проект, демонстрирующий:

- простой HTTP Echo Server на сокетах;
- сборку с помощью CMake;
- запуск в Docker;
- использование VS Code Dev Containers, причём один и тот же Docker‑образ используется и для разработки, и для «боевого» запуска.

## Поведение HTTP Echo сервера

Приложение:

- слушает порт **8080** на всех интерфейсах (`0.0.0.0`);
- принимает HTTP‑запрос;
- возвращает ответ `200 OK`, где в теле содержит текст полученного HTTP‑запроса.

Пример запроса:

```bash
curl -v http://localhost:8080/ -X POST -d "Hello from curl"
```

В ответе в теле будет видно примерно следующее:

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

## Структура проекта

- `src/echo_server.cpp` — точка входа, реализация HTTP Echo сервера.
- `CMakeLists.txt` — конфигурация сборки с помощью CMake, собирает бинарник `echo_server`.
- `.devcontainer/`:
  - `Dockerfile` — Docker‑образ, используемый и для разработки (Dev Container), и для запуска сервера.
  - `devcontainer.json` — конфигурация VS Code Dev Containers.
- `.gitignore`, `.dockerignore` — списки исключений для Git и Docker.

## Требования (для сборки без Docker/Dev Container)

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

## Сборка и запуск без Docker

### Вариант 1. Linux / macOS

```bash
# Клонируем репозиторий
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурируем проект (out-of-source сборка в папку build)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Собираем проект
cmake --build build

# Запускаем HTTP Echo сервер
./build/echo_server
```

Проверка сервера:

```bash
curl -v http://localhost:8080/ -X POST -d "Hello from host"
```

---

### Вариант 2. Windows (PowerShell / cmd)

```powershell
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

# Конфигурация (по умолчанию - генератор Visual Studio)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Сборка (для многоконфигурационных генераторов указываем конфигурацию)
cmake --build build --config Release

# Запуск (путь будет зависеть от генератора)
.\build\Release\echo_server.exe
```

Проверка:

```powershell
curl -v http://localhost:8080/ -Method POST -Body "Hello from Windows"
```

(или через Postman по адресу `http://localhost:8080/`.)

---

## Запуск в Docker (общий контейнер для разработки и продакшена)

Для Docker используется один и тот же Dockerfile из папки `.devcontainer/`:

### Сборка Docker‑образа

Из корня проекта:

```bash
docker build -f .devcontainer/Dockerfile -t calc-echo .
```

### Запуск контейнера с пробросом порта

```bash
docker run --rm -p 8080:8080 calc-echo
```

Контейнер автоматически запустит `echo_server` и будет слушать порт 8080.

Проверка с хоста:

```bash
curl -v http://localhost:8080/ -X POST -d "Hello from Docker"
```

Или через Postman:

- Method: `POST`
- URL: `http://localhost:8080/`
- Body → raw → Text → любой текст
- `Send` — в ответе увидите эхо вашего HTTP‑запроса.

---

## Запуск внутри Dev Container (VS Code)

Dev Container использует тот же Dockerfile, что и «боевой» контейнер.

1. Откройте папку проекта `Calc` в VS Code.
2. Вызовите команду:
   - `Dev Containers: Reopen in Container`
3. Дождитесь сборки и запуска контейнера.
4. Откройте встроенный терминал VS Code (Ctrl+Shift+``) — вы будете в директории `/app`.
5. Соберите и запустите сервер (если хотите пересобрать его в Debug):

   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
   cmake --build build
   ./build/echo_server
   ```

6. С хоста (за счёт настройки devcontainer, порт 8080 проброшен) можно проверить:

   ```bash
   curl -v http://localhost:8080/ -X POST -d "Hello from Dev Container"
   ```

