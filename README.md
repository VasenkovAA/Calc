# Calc — HTTP Calculator Server & CLI Client

Этот `README` описывает новый функционал уровней **Level 7–10**:

- **HTTP Calculator Server** — сервер удалённых вычислений по HTTP/JSON.
- **CLI‑клиент `calc`** — утилита командной строки, которая ходит на этот сервер.
- **Переменные и несколько операторов в одном выражении** (`;`).
- **Состояние между запросами (stateful) и команда `clean`**.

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
  - JSON: `{ "err": "описание_ошибки" }`
- Для вычисления выражения использует рекурсивный парсер:
  - операции: `+ - * /`
  - скобки: `(` и `)`
  - приоритет: `*` и `/` выше, чем `+` и `-`
  - унарный плюс/минус: `-5`, `+(2+2)`, `-(-1)` и т.д.
  - **несколько операторов в одном `exp`, разделённых `;`**
  - **переменные и присваивания**: `x = 2 + 3; x * 2`
  - **глобальное состояние**: переменные сохраняются между запросами,
    пока сервер работает
  - **команда сброса состояния**: `{"cmd": "clean"}`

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

Новый код уровней 7–10:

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

#### 4.2. Режим вычисления выражения (`exp`)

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

##### 4.2.1. Переменные и несколько операторов в одном `exp`

Поле `exp` может содержать **несколько операторов**, разделённых `;`.
Поддерживаются **переменные и присваивания**:

```json
{ "exp": "var = 2 + 3; var * 2" }
```

Ответ:

```json
{ "res": 10 }
```

Здесь:

- `var = 2 + 3` — присваивание (`var = 5`),
- `var * 2` — последнее выражение → результат `10`.

Неизвестная переменная:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "foo = 2 + 3; bar * 2" }'
# { "err": "Unknown variable 'bar'" }
```

##### 4.2.2. Присваивание без результата

Если `exp` содержит только присваивания, сервер отвечает **пустым объектом**:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "pi=3.14" }'
# {}
```

Переменная `pi` при этом **сохраняется в состоянии сервера** (см. ниже).

#### 4.3. Stateful‑поведение (Level 10) и `clean`

Сервер хранит переменные в общем состоянии, пока он запущен.

Пример:

```bash
# 1. Сохраняем pi
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "pi=3.14" }'
# {}

# 2. Используем pi в следующем запросе
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 * pi * 3" }'
# { "res": 18.84 }
```

Специальная команда `clean` сбрасывает всё состояние (все переменные):

```bash
# Сброс состояния
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "cmd": "clean" }'
# {}

# Повторная попытка использовать pi
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 * pi * 3" }'
# { "err": "Unknown variable 'pi'" }
```

#### 4.4. Ошибки (`err`)

При ошибке синтаксиса, делении на ноль, неизвестной переменной и т.п.:

- HTTP‑статус: `400 Bad Request`
- JSON‑тело: `{ "err": "<описание>" }`

Примеры:

```bash
curl -v http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 / 0" }'
```

Ответ (фрагмент):

```http
HTTP/1.1 400 Bad Request
Content-Type: application/json; charset=utf-8
...

{ "err": "Деление на ноль" }
```

Неизвестная переменная:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "foo" }'
# { "err": "Unknown variable 'foo'" }
```

Некорректный JSON (нет ни `cmd`, ни `exp`):

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "foo": "bar" }'
# { "err": "JSON должен содержать одно из полей: \"cmd\" или \"exp\"" }
```

---

## 5. CLI‑клиент `calc`

### 5.1. Общая идея

CLI‑утилита `calc`:

- подключается к `127.0.0.1:8080`;
- по `-c` отправляет JSON `{ "cmd": "<текст>" }`;
- по `-e` отправляет JSON `{ "exp": "<выражение>" }`;
- выводит:
  - либо результат (`res`);
  - либо ошибку из поля `err`.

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

#### 5.2.1. Переменные, несколько операторов и состояние

Пример с несколькими операторами через `;`:

```bash
./build/calc -e "var = 2 + 3; var * 2"
# 10
```

Здесь:

- присваивание `var = 2 + 3` происходит «тихо» (без вывода),
- результатом всего `exp` считается значение последнего выражения `var * 2`.

**Stateful‑поведение (Level 10):**

```bash
./build/calc -e "pi=3.14"
# (ничего не печатается — сервер вернул {})

./build/calc -e "2 * pi * 3"
# 18.84
```

Переменные сохраняются **между вызовами `calc`**, пока работает один и тот же сервер.

Команда сброса состояния:

```bash
./build/calc -c clean
# (ничего не печатается — сервер вернул {})

./build/calc -e "2 * pi * 3"
# error: Unknown variable 'pi'
```

Сообщения об ошибках всегда идут в STDERR и начинаются с `error:`,
код выхода программы — `1`.

#### 5.2.2. Многострочные выражения и shell‑подводные камни

Так как:

- `;` в `bash` — разделитель команд;
- `*` — расширение по маске файлов;

**выражение рекомендуется всегда брать в кавычки**, особенно если в нём есть `;`
или `*`.

Многострочный пример:

```bash
./build/calc -e "foo = 2 + 3; bar = 54; \
bar * 2"
# 108
```

Здесь:

- кавычки начинаются до `foo`,
- `\` в конце строки склеивает строки в одну для shell,
- внутрь `calc` попадает один аргумент:

  ```text
  foo = 2 + 3; bar = 54; bar * 2
  ```

**Ошибочный вариант:**

```bash
./build/calc -e foo = 2 + 3; \
bar * 2
```

shell видит это как две команды:

1. `./build/calc -e foo = 2 + 3`
2. `bar * 2` (тут `bar` — имя программы, `*` разворачивается в список файлов).

В результате:

- `calc` обрабатывает только `foo = 2 + 3`,
- затем `bash` выдаёт: `bar: command not found`.

То же относится к `*` без кавычек — вместо `2 * pi * 3` на сервер может уехать
что‑то вроде `2 CMakeLists.txt src ... pi * 3`.

Используй кавычки:

```bash
./build/calc -e "2 * pi * 3"
```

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
# error: Ожидалось число
# (код выхода 1)
```

Неизвестная переменная:

```bash
./build/calc -e "foo"
# error: Unknown variable 'foo'
# (код выхода 1)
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

В этом `README` описан только новый код уровней **7–10**:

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
