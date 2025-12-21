# Calc — HTTP Calculator Server & CLI Client

Этот `README` описывает только новый функционал уровней **Level 7–8**:

- **HTTP Calculator Server** — сервер удалённых вычислений по HTTP/JSON.
- **CLI‑клиент `calc`** — утилита командной строки, которая ходит на этот сервер.

Документация по предыдущим уровням (консольный калькулятор, HTTP Echo Server, Dev Container, Docker и т.п.) находится в отдельной ветке:

👉 Подробный `README` для уровней до **Level 7**:  
https://github.com/VasenkovAA/Calc/tree/level_7

---

## 1. Обзор

### HTTP Calculator Server (`http_calc_server`)

- Принимает HTTP‑запросы на порту **8080**.
- Ожидает в теле запроса JSON:
  - `{ "cmd": "echo" }` → отвечает `{ "res": "echo" }`
  - `{ "exp": "2 + 2" }` → отвечает `{ "res": 4 }`
- В случае ошибки возвращает:
  - HTTP‑статус: `400 Bad Request`
  - JSON: `{ "error": "описание_ошибки" }`
- Для вычисления выражения использует рекурсивный парсер:
  - операции: `+ - * /`
  - скобки: `(` и `)`
  - приоритет: `*` и `/` выше, чем `+` и `-`
  - унарный плюс/минус: `-5`, `+(2+2)`, `-(-1)` и т.д.
  - **последовательность операторов, разделённых `;`**
  - **переменные и присваивания**: `x = 2 + 3; x * 2`

> Переменные живут только в рамках одного HTTP‑запроса (`exp`) и не
> сохраняются между запросами.

### CLI‑клиент (`calc`)

- Обращается к локальному HTTP Calculator Server по адресу `127.0.0.1:8080`.
- Формирует JSON‑запрос, отправляет его по HTTP и выводит результат в консоль.
- Интерфейс:

  ```bash
  calc -c <text>          # отправить { "cmd": "<text>" } и вывести поле res
  calc -e <expr ...>      # отправить { "exp": "<expr>" } и вывести res
  ```

  Примеры:

  ```bash
  calc -c echo
  # echo

  calc -e 2 + 2
  # 4
  ```

---

## 2. Структура и целевые бинарники

Новый код уровней 7–8:

- `src/http_calc_server.cpp` — HTTP Calculator Server.
- `src/cli_client.cpp` — CLI‑клиент к серверу.

В `CMakeLists.txt` для них заведены цели:

- `http_calc_server` — HTTP‑сервер.
- `calc_cli` с `OUTPUT_NAME "calc"` — CLI‑клиент (бинарник будет называться `calc`).

В каталоге сборки (`build/`) после компиляции появятся:

- `http_calc_server`
- `calc` (CLI‑клиент)

Остальные цели (локальный калькулятор, echo‑сервер и т.п.) описаны в `README` ветки `level_7`.

---

## 3. Сборка

### Требования

- CMake **3.16+**
- Компилятор C++ с поддержкой **C++17**:
  - GCC 9+ / Clang 10+ / MSVC 2019+
- Linux / macOS (используются POSIX‑сокеты в сервере и клиенте)

> На Windows код клиента и сервера потребует адаптации под WinSock.

### Сборка (Linux / macOS)

```bash
git clone git@github.com:VasenkovAA/Calc.git
cd Calc

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

После сборки:

```bash
ls build/
# … http_calc_server, calc, ...
```

---

## 4. HTTP Calculator Server

### Запуск сервера

```bash
./build/http_calc_server
```

Сервер начнёт слушать порт `8080` на `0.0.0.0` и выводить в консоль:

```text
HTTP Calculator Server listening on port 8080...
```

### Формат HTTP‑API

- Адрес: `http://<host>:8080/`
- Метод: `POST`
- Заголовки: рекомендуется `Content-Type: application/json`
- Тело запроса — JSON‑объект:

#### 4.1. Режим echo

**Запрос:**

```json
{ "cmd": "echo" }
```

**Ответ:**

```json
{ "res": "echo" }
```

Можно передавать любую строку:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "cmd": "hello from client" }'
# { "res": "hello from client" }
```

#### 4.2. Режим вычисления выражения

**Запрос с одним выражением:**

```json
{ "exp": "2 + 2" }
```

**Ответ:**

```json
{ "res": 4 }
```

Примеры:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 + 2" }'
# { "res": 4 }

curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "(1 + 2) * 3 - 4 / 2" }'
# { "res": 7 }
```

##### 4.2.1. Переменные и несколько операторов в `exp`

Поле `exp` может содержать **несколько операторов**, разделённых `;`.  
Поддерживаются **переменные и присваивания**:

```json
{ "exp": "var = 2 + 3; var * 2" }
```

Ответ:

```json
{ "res": 10 }
```

При обращении к неизвестной переменной сервер вернёт ошибку:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "foo = 2 + 3; bar * 2" }'
# { "error": "Unknown variable 'bar'" }
```

> Переменные действуют только в пределах одного значения `exp` (одного HTTP‑запроса).

#### 4.3. Ошибки

Некорректное выражение или деление на ноль:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 / 0" }'
```

Фрагмент ответа:

```http
HTTP/1.1 400 Bad Request
Content-Type: application/json; charset=utf-8
...

{ "error": "Деление на ноль" }
```

Пример с неизвестной переменной:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "bar * 2" }'
# { "error": "Unknown variable 'bar'" }
```

Некорректный JSON (отсутствуют поля `cmd` и `exp`):

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "foo": "bar" }'
# { "error": "JSON должен содержать одно из полей: \"cmd\" или \"exp\"" }
```

---

## 5. CLI‑клиент `calc`

### 5.1. Общая идея

CLI‑утилита `calc`:

- подключается к `127.0.0.1:8080`;
- по `-c` отправляет JSON `{ "cmd": "<текст>" }`;
- по `-e` отправляет JSON `{ "exp": "<выражение>" }`;
- выводит либо результат (`res`), либо текст ошибки (`error`).

Требование: перед запуском клиента должен быть запущен `http_calc_server`.

### 5.2. Использование

```bash
./build/calc -c <text>
./build/calc -e <expr ...>
```

Флаг можно записывать как:

- `-c` или `--cmd`
- `-e` или `--exp`

Примеры базового использования:

```bash
./build/calc -c echo
# echo

./build/calc -c "hello from cli"
# hello from cli

./build/calc -e 2 + 2
# 4

./build/calc -e "(1 + 2) * 3 - 4 / 2"
# 7
```

#### 5.2.1. Переменные и несколько операторов

Выражение после `-e` может содержать несколько операторов через `;` и переменные:

```bash
./build/calc -e "var = 2 + 3; var * 2"
# 10
```

Неизвестная переменная:

```bash
./build/calc -e "foo = 2 + 3; bar * 2"
# Unknown variable 'bar'
```

> Ошибки выводятся в STDERR, код выхода программы — `1`.

#### 5.2.2. Многострочный ввод через CLI

Так как `;` для оболочки (`bash`, `zsh`) — это разделитель команд,
**выражение нужно целиком брать в кавычки**, иначе оно развалится на
несколько команд оболочки.

Многострочный пример:

```bash
./build/calc -e "var = 2 + 3; \
var * 2"
# 10
```

Здесь:

- кавычки начинаются до `var`,
- `\` в конце первой строки экранирует перевод строки,
- всё выражение в кавычках попадает в `calc` как один аргумент для `-e`:
  `var = 2 + 3; var * 2`.

Без кавычек:

```bash
./build/calc -e var = 2 + 3; \
bar * 2
```

оболочка воспримет как две разные команды:

1. `./build/calc -e var = 2 + 3`
2. `bar * 2` (вторая упадёт с `bar: command not found`).

### 5.3. Примеры негативных тестов

Без запущенного сервера:

```bash
./build/calc -e 2 + 2
# Usage: ...
# Ошибка: connect failed: Connection refused
# (код выхода 1)
```

Некорректный синтаксис выражения:

```bash
./build/calc -e "2 +"
# Ошибка с сервера (например "Ожидалось число") будет показана:
# Ожидалось число
```

Некорректный вызов клиента:

```bash
./build/calc
# Usage: ...
# Ошибка: Недостаточно аргументов

./build/calc -x 1 2 3
# Usage: ...
# Ошибка: Неизвестный флаг: -x
```

---

## 6. Документация по предыдущим уровням

В этом `README` описан только новый код уровней **Level 8**:

- `src/http_calc_server.cpp`
- `src/cli_client.cpp`

Подробная документация по:

- консольному калькулятору (REPL),
- HTTP Echo Server,
- Dev Containers,
- Docker‑образу,
- структуре проекта целиком,

находится в ветке `level_7`:

👉 https://github.com/VasenkovAA/Calc/tree/level_7
