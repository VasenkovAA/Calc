# Calc — HTTP Calculator Server & CLI Client

Этот `README` описывает новый функционал уровней **Level 7–11**:

- **HTTP Calculator Server** — сервер удалённых вычислений по HTTP/JSON.
- **CLI‑клиент `calc`** — утилита командной строки, которая ходит на этот сервер.
- **Переменные и несколько операторов в одном выражении** (`;`).
- **Состояние между запросами (stateful)**.
- **Сессии пользователей (`user`) и сброс состояния по сессии**.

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
  - **глобальное состояние**: переменные сохраняются между запросами
  - **сессии**: состояние раздельно по пользователям (`"user"`)
  - **команда сброса состояния текущей сессии**: `{"cmd": "clean", "user": "..."}`

### CLI‑клиент (`calc`)

- Обращается к локальному HTTP Calculator Server по адресу `127.0.0.1:8080`.
- Формирует JSON‑запрос, отправляет его по HTTP и выводит результат в консоль.
- Интерфейс:

  ```bash
  calc [-u user] -c <text>
  calc [-u user] -e <expr ...>
  ```

  Примеры:

  ```bash
  calc -c echo
  # echo

  calc -u student -e "pi=3.14"
  calc -u student -e "2 * pi * 3"
  # 18.84
  ```

---

## 2. Структура и целевые бинарники

Новый код уровней 7–11:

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

  - обязательное одно из полей: `"cmd"` или `"exp"`.
  - необязательное поле `"user"` (имя сессии/пользователя).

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

С указанием пользователя:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "user": "alice", "cmd": "echo" }'
# { "res": "echo" }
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

- `var = 2 + 3` — присваивание (`var = 5`), результат этого оператора не возвращается;
- `var * 2` — последнее выражение → итоговый результат `10`.

Неизвестная переменная:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "foo = 2 + 3; bar * 2" }'
# { "err": "Unknown variable 'bar'" }
```

##### 4.2.2. Присваивание без результата (`{}`)

Если `exp` содержит только присваивания, сервер отвечает **пустым объектом**:

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "pi=3.14" }'
# {}
```

Переменная `pi` при этом сохраняется в состоянии (сессии), и может быть использована позже.

#### 4.3. Stateful‑поведение (Level 10)

Сервер хранит переменные в состоянии между запросами.

Без указания `user` используется **общая анонимная сессия**:

```bash
# 1. Сохраняем pi в анонимной сессии
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "pi=3.14" }'
# {}

# 2. Используем pi в следующем запросе (та же сессия)
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 * pi * 3" }'
# { "res": 18.84 }
```

Команда сброса состояния (см. также §4.4 и §6):

```bash
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "cmd": "clean" }'
# {}

curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 * pi * 3" }'
# { "err": "Unknown variable 'pi'" }
```

#### 4.4. Сессии по пользователю (Level 11)

Сессия определяется строковым полем `"user"` в JSON‑запросе:

- у каждого `user` — свой набор переменных;
- **`clean` очищает только состояние данной сессии**;
- запросы без `"user"` используют общую анонимную сессию и не зависят от сессий пользователей.

Пример из задания:

```bash
# 1. В сессии "student" сохраняем pi
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "user": "student", "exp": "pi=3.14" }'
# {}

# 2. Без user — другая сессия (анонимная), pi здесь не доступна
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 * pi * 3" }'
# { "err": "Unknown variable 'pi'" }

# 3. В сессии "student" pi доступна
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "user": "student", "exp": "2 * pi * 3" }'
# { "res": 18.84 }

# 4. Сбрасываем состояние только для "student"
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "user": "student", "cmd": "clean" }'
# {}

# 5. После clean в той же сессии переменная исчезает
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "user": "student", "exp": "2 * pi * 3" }'
# { "err": "Unknown variable 'pi'" }
```

#### 4.5. Ошибки (`err`)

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
- по `-c` отправляет JSON `{ "cmd": "<текст>" }` (и опционально `"user"` при `-u`);
- по `-e` отправляет JSON `{ "exp": "<выражение>" }` (и опционально `"user"` при `-u`);
- выводит:
  - либо результат (`res`);
  - либо ошибку из поля `err`.

Требование: перед запуском клиента должен быть запущен `http_calc_server`.

### 5.2. Использование

```bash
./build/calc [-u user] -c <text>
./build/calc [-u user] -e <expr ...>
```

Флаг пользователя:

- `-u <user>` или `--user <user>`

Флаги режима:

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

- присваивание `var = 2 + 3` выполняется «тихо» (сервер отвечает `{}`),
- результатом всего `exp` считается значение последнего выражения `var * 2`.

**Stateful‑поведение без user:**

```bash
./build/calc -e "pi=3.14"
# (ничего не печатается — сервер вернул {})

./build/calc -e "2 * pi * 3"
# 18.84
```

Переменная `pi` сохраняется в анонимной сессии и доступна в последующих вызовах `calc`, пока работает тот же сервер.

#### 5.2.2. Сессии (`-u user`) и clean

Сессия задаётся флагом `-u`:

```bash
./build/calc -u student -e "pi=3.14"
# (ничего не выводится)

./build/calc -e "2 * pi * 3"
# error: Unknown variable 'pi'  (анонимная сессия, pi там не определена)

./build/calc -u student -e "2 * pi * 3"
# 18.84
```

Команда сброса состояния для конкретной сессии:

```bash
./build/calc -u student -c clean
# (ничего не выводится — {})

./build/calc -u student -e "2 * pi * 3"
# error: Unknown variable 'pi'
```

Сообщения об ошибках идут в STDERR и начинаются с `error:`, код выхода программы — `1`.

#### 5.2.3. Многострочные выражения и shell‑подводные камни

Так как:

- `;` в `bash` — разделитель команд;
- `*` — расширение по маске файлов;

**выражение рекомендуется брать в кавычки**, особенно если в нём есть `;` или `*`.

Многострочный пример:

```bash
./build/calc -u student -e "foo = 2 + 3; bar = 54; \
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

**Ошибочный вариант (без кавычек):**

```bash
./build/calc -e foo = 2 + 3; \
bar * 2
```

shell видит это как две команды:

1. `./build/calc -e foo = 2 + 3`
2. `bar * 2`  (тут `bar` — имя программы, `*` разворачивается в список файлов).

Результат:

- `calc` обрабатывает только первую строку;
- затем `bash` выдаёт: `bar: command not found`.

То же самое может происходить с `*` без кавычек — вместо `2 * pi * 3` на сервер уезжает что‑то вроде `2 CMakeLists.txt src ... pi * 3`.

Используй кавычки:

```bash
./build/calc -e "2 * pi * 3"
./build/calc -u alice -e "x = 1; x * 2"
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

## 6. Краткое резюме протокола JSON

- **Поля запроса:**
  - `cmd: string` — режим команд.
  - `exp: string` — режим вычисления выражения.
  - `user: string` *(опционально)* — имя сессии/пользователя.
  - Должно быть **ровно одно** из `cmd` или `exp`.

- **Успешный ответ:**
  - `{ "res": <number_or_string> }` — есть видимый результат.
  - `{}` — успешный ответ без видимого результата (присваивания, `clean` и т.п.).

- **Ошибочный ответ:**
  - HTTP‑код: `400`
  - JSON: `{ "err": "<описание_ошибки>" }`

- **Сессии:**
  - Если `user` не указан → используется общая анонимная сессия.
  - Если `user` указан → состояние (переменные) отдельно для каждого `user`.
  - `{"cmd": "clean", "user": "X"}` очищает только состояние пользователя `X`.

---

## 7. Документация по предыдущим уровням

В этом `README` описан только новый код уровней **7–11**:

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