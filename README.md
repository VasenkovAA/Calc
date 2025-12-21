# Calc — HTTP калькулятор и CLI‑клиент

Простой HTTP‑сервер для вычисления арифметических выражений и утилита командной строки для работы с ним.

---

## 1. Сборка

Требования:

- CMake 3.16+
- Компилятор C++ с поддержкой C++17 (g++/clang++)
- Linux (используются POSIX‑сокеты)

Копирование:

```bash
git clone git@github.com:VasenkovAA/Calc.git -b level_12
cd Calc
```

Открыть в vs code:

```bash
code .
```

Открыть с dev-container:

F1 -> Dev Containers: Reopen in Container

Сборка:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

После этого в `build/` появятся бинарники:

- `http_calc_server`
- `calc_cli` (CLI‑клиент)

---

## 2. Запуск

### 2.1. Сервер

Запустить сервер:

```bash
./build/http_calc_server
```

По умолчанию он слушает порт `8080` на всех интерфейсах (`0.0.0.0`).

### 2.2. CLI‑клиент

CLI‑клиент обращается к серверу `127.0.0.1:8080`. Перед использованием сервер должен быть запущен.

Формат вызова:

```bash
./build/calc_cli [-u user] -c <text>
./build/calc_cli [-u user] -e <expr ...>
```

- `-c, --cmd` — отправить команду (`cmd`)
- `-e, --exp` — отправить выражение (`exp`)
- `-u, --user` — имя пользователя/сессии (опционально)

Примеры:

```bash
# echo-команда
./build/calc_cli -c echo
# => echo

# выражение
./build/calc_cli -e "2 + 2"
# => 4

# переменные и сессии
./build/calc_cli -u student -e "pi=3.14"
./build/calc_cli -u student -e "2 * pi * 3"
# => 18.84

# очистка состояния сессии
./build/calc_cli -u student -c clean
```

---

## 3. Формат данных

### 3.1. HTTP‑запрос к серверу

Сервер принимает HTTP POST на `http://<host>:8080/` с JSON‑телом.

Поддерживаются поля:

- `cmd: string` — текст команды:
  - `"echo"` — сервер вернёт тот же текст
  - `"clean"` — сбросить переменные в текущей сессии
- `exp: string` — арифметическое выражение:
  - операции `+ - * /`
  - скобки `(` и `)`
  - присваивания и несколько операторов: `x = 2 + 3; x * 2`
- `user: string` (опционально) — имя сессии/пользователя  
  (переменные сохраняются отдельно для разных `user`)

В одном запросе должно быть **ровно одно** из полей `cmd` или `exp`.

Примеры с `curl`:

```bash
# echo
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "cmd": "echo" }'

# выражение
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "exp": "2 + 2" }'

# выражение с сессией
curl -s http://localhost:8080/ \
  -H "Content-Type: application/json" \
  -d '{ "user": "student", "exp": "pi=3.14; 2*pi*3" }'
```

### 3.2. Ответы сервера

- Успех с результатом:

  ```json
  { "res": 4 }
  ```

  или

  ```json
  { "res": "echo" }
  ```

- Успех без видимого результата (присваивание, clean):

  ```json
  {}
  ```

- Ошибка (HTTP 400):

  ```json
  { "err": "описание_ошибки" }
  ```

CLI‑клиент в случае `err` пишет сообщение в STDERR и возвращает код `1.



## Трекер фич:

- [x] CTEST
- [x] CI
- [ ] Clang-format
- [ ] Clang-tidy
- [ ] Прхитектурные изменения