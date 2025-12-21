#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cctype>
#include <cmath>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

// ======================== Глобальное состояние и сессии ========================

struct CalcState {
    std::unordered_map<std::string, double> vars;
};

static CalcState g_defaultState;

static std::unordered_map<std::string, CalcState> g_sessions;

// ======================== Вспомогательные функции ========================

std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() &&
           std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string escapeJsonString(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (char c : in) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;      break;
        }
    }
    return out;
}

// ======================== Парсер выражений ========================

class Parser {
public:
    struct Result {
        bool hasValue = false;
        double value = 0.0;
    };

    Parser(const std::string& input, CalcState& st)
        : s(input), pos(0), state(st) {}

    Result parse() {
        Result res;
        bool haveStatement = false;

        while (true) {
            skipSpaces();
            if (pos >= s.size()) {
                if (!haveStatement) {
                    throw std::runtime_error("Пустое выражение");
                }
                break;
            }

            StatementResult st = parseStatement();
            res.hasValue = st.hasValue;
            res.value = st.value;
            haveStatement = true;

            skipSpaces();
            if (peek() == ';') {
                get();
                continue;
            } else {
                break;
            }
        }

        skipSpaces();
        if (pos != s.size()) {
            throw std::runtime_error("Ожидался символ ';' или конец ввода");
        }

        return res;
    }

private:
    struct StatementResult {
        bool hasValue = false;
        double value = 0.0;
    };

    const std::string s;
    std::size_t pos;
    CalcState& state;

    char peek() const {
        if (pos >= s.size()) return '\0';
        return s[pos];
    }

    char get() {
        if (pos >= s.size()) return '\0';
        return s[pos++];
    }

    void skipSpaces() {
        while (std::isspace(static_cast<unsigned char>(peek()))) {
            ++pos;
        }
    }

    StatementResult parseStatement() {
        skipSpaces();
        std::size_t savedPos = pos;

        if (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') {
            std::string name = parseIdentifier();
            skipSpaces();
            if (peek() == '=') {
                get(); // '='
                double value = parseExpression();
                state.vars[name] = value;
                return StatementResult{false, 0.0};
            }
            pos = savedPos;
        }

        double v = parseExpression();
        return StatementResult{true, v};
    }

    double parseExpression() {
        double value = parseTerm();
        while (true) {
            skipSpaces();
            char op = peek();
            if (op == '+' || op == '-') {
                get(); // op
                double rhs = parseTerm();
                if (op == '+') value += rhs;
                else value -= rhs;
            } else {
                break;
            }
        }
        return value;
    }

    double parseTerm() {
        double value = parseFactor();
        while (true) {
            skipSpaces();
            char op = peek();
            if (op == '*' || op == '/') {
                get(); // op
                double rhs = parseFactor();
                if (op == '*') {
                    value *= rhs;
                } else {
                    if (rhs == 0.0) {
                        throw std::runtime_error("Деление на ноль");
                    }
                    value /= rhs;
                }
            } else {
                break;
            }
        }
        return value;
    }

    double parseFactor() {
        skipSpaces();
        char c = peek();

        if (c == '+' || c == '-') {
            get();
            double v = parseFactor();
            return (c == '-') ? -v : v;
        }

        if (c == '(') {
            get();
            double v = parseExpression();
            skipSpaces();
            if (peek() != ')') {
                throw std::runtime_error("Ожидалась закрывающая скобка ')'");
            }
            get();
            return v;
        }

        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            std::string name = parseIdentifier();
            auto it = state.vars.find(name);
            if (it == state.vars.end()) {
                throw std::runtime_error("Unknown variable '" + name + "'");
            }
            return it->second;
        }

        return parseNumber();
    }

    std::string parseIdentifier() {
        skipSpaces();
        char c = peek();
        if (!std::isalpha(static_cast<unsigned char>(c)) && c != '_') {
            throw std::runtime_error("Ожидалось имя переменной");
        }

        std::string name;
        while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
            name.push_back(get());
        }
        return name;
    }

    double parseNumber() {
        skipSpaces();
        std::size_t start = pos;

        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            get();
        }

        if (peek() == '.') {
            get();
            while (std::isdigit(static_cast<unsigned char>(peek()))) {
                get();
            }
        }

        if (start == pos) {
            throw std::runtime_error("Ожидалось число");
        }

        std::string token = s.substr(start, pos - start);
        try {
            return std::stod(token);
        } catch (...) {
            throw std::runtime_error("Некорректное число: " + token);
        }
    }
};

// ======================== Минимальный JSON-парсер ========================

bool findJsonStringField(const std::string& body,
                         const std::string& key,
                         std::string& value,
                         std::string& error) {
    std::string pattern = "\"" + key + "\"";
    std::size_t keyPos = body.find(pattern);
    if (keyPos == std::string::npos) {
        return false; // поля нет
    }

    std::size_t colonPos = body.find(':', keyPos + pattern.size());
    if (colonPos == std::string::npos) {
        error = "Некорректный JSON: пропущен ':' после ключа \"" + key + "\"";
        return false;
    }

    std::size_t startQuote = body.find('"', colonPos);
    if (startQuote == std::string::npos) {
        error = "Некорректный JSON: ожидается '\"' в значении ключа \"" + key + "\"";
        return false;
    }
    std::size_t endQuote = body.find('"', startQuote + 1);
    if (endQuote == std::string::npos) {
        error = "Некорректный JSON: незакрытая строка значения для \"" + key + "\"";
        return false;
    }

    value = body.substr(startQuote + 1, endQuote - startQuote - 1);
    return true;
}

enum class RequestType {
    Unknown,
    Cmd,
    Exp
};

struct ParsedRequest {
    RequestType type = RequestType::Unknown;
    std::string cmd;
    std::string expression;

    bool hasUser = false;
    std::string user;

    std::string error;
};

ParsedRequest parseRequestJson(const std::string& bodyRaw) {
    ParsedRequest req;
    std::string body = trim(bodyRaw);
    if (body.empty()) {
        req.error = "Пустое тело запроса";
        return req;
    }

    std::string cmdVal;
    std::string expVal;
    std::string userVal;
    std::string err;

    bool hasUser = findJsonStringField(body, "user", userVal, err);
    if (!err.empty()) {
        req.error = err;
        return req;
    }

    bool hasCmd = findJsonStringField(body, "cmd", cmdVal, err);
    if (!err.empty()) {
        req.error = err;
        return req;
    }

    bool hasExp = findJsonStringField(body, "exp", expVal, err);
    if (!err.empty()) {
        req.error = err;
        return req;
    }

    if (hasCmd && hasExp) {
        req.error = "JSON не должен содержать одновременно поля \"cmd\" и \"exp\"";
        return req;
    }

    if (!hasCmd && !hasExp) {
        req.error = "JSON должен содержать одно из полей: \"cmd\" или \"exp\"";
        return req;
    }

    if (hasUser) {
        req.hasUser = true;
        req.user = userVal;
    }

    if (hasCmd) {
        req.type = RequestType::Cmd;
        req.cmd = cmdVal;
    } else {
        req.type = RequestType::Exp;
        req.expression = expVal;
    }

    return req;
}

CalcState& getSession(const ParsedRequest& req) {
    if (req.hasUser) {
        return g_sessions[req.user];
    }
    return g_defaultState;
}

// ======================== Формирование HTTP-ответов ========================

std::string buildHttpResponse(int statusCode, const std::string& body) {
    std::string statusText;
    switch (statusCode) {
        case 200: statusText = "OK"; break;
        case 400: statusText = "Bad Request"; break;
        default:  statusText = "Error"; break;
    }

    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: application/json; charset=utf-8\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    return oss.str();
}

std::string makeSuccessCmdResponse(const std::string& cmd) {
    std::ostringstream oss;
    oss << "{ \"res\": \"" << escapeJsonString(cmd) << "\" }";
    return oss.str();
}

std::string makeSuccessExpResponse(double value) {
    std::ostringstream tmp;
    tmp.setf(std::ios::fixed);
    tmp.precision(15);
    tmp << value;
    std::string num = tmp.str();

    auto pos = num.find('.');
    if (pos != std::string::npos) {
        while (!num.empty() && num.back() == '0') num.pop_back();
        if (!num.empty() && num.back() == '.') num.pop_back();
    }

    if (num.empty()) {
        num = "0";
    }

    std::ostringstream oss;
    oss << "{ \"res\": " << num << " }";
    return oss.str();
}

std::string makeEmptyResponse() {
    return "{}";
}

std::string makeErrorResponse(const std::string& msg) {
    std::ostringstream oss;
    oss << "{ \"err\": \"" << escapeJsonString(msg) << "\" }";
    return oss.str();
}

// ======================== HTTP Calculator Server ========================

constexpr int PORT = 8080;
constexpr int BACKLOG = 10;
constexpr size_t BUF_SIZE = 4096;

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(server_fd,
             reinterpret_cast<sockaddr*>(&addr),
             sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "HTTP Calculator Server listening on port "
              << PORT << "...\n";

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd,
                               reinterpret_cast<sockaddr*>(&client_addr),
                               &client_len);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        std::string request;
        char buffer[BUF_SIZE];
        ssize_t bytes_read;

        while ((bytes_read = recv(client_fd, buffer,
                                  sizeof(buffer), 0)) > 0) {
            request.append(buffer, buffer + bytes_read);
            if (bytes_read < static_cast<ssize_t>(sizeof(buffer))) {
                break;
            }
        }

        if (bytes_read < 0) {
            perror("recv");
            close(client_fd);
            continue;
        }

        std::size_t headerEnd = request.find("\r\n\r\n");
        if (headerEnd == std::string::npos) {
            std::string body = makeErrorResponse("Некорректный HTTP-запрос");
            std::string resp = buildHttpResponse(400, body);
            send(client_fd, resp.data(), resp.size(), 0);
            close(client_fd);
            continue;
        }

        std::string body = request.substr(headerEnd + 4);

        ParsedRequest parsed = parseRequestJson(body);
        int statusCode = 200;
        std::string jsonResponse;

        if (!parsed.error.empty()) {
            statusCode = 400;
            jsonResponse = makeErrorResponse(parsed.error);
        } else if (parsed.type == RequestType::Cmd) {
            CalcState& st = getSession(parsed);
            if (parsed.cmd == "clean") {
                st.vars.clear();
                jsonResponse = makeEmptyResponse();
            } else {
                jsonResponse = makeSuccessCmdResponse(parsed.cmd);
            }
        } else if (parsed.type == RequestType::Exp) {
            try {
                CalcState& st = getSession(parsed);
                Parser p(parsed.expression, st);
                Parser::Result r = p.parse();
                if (r.hasValue) {
                    jsonResponse = makeSuccessExpResponse(r.value);
                } else {
                    jsonResponse = makeEmptyResponse();
                }
            } catch (const std::exception& ex) {
                statusCode = 400;
                jsonResponse = makeErrorResponse(ex.what());
            }
        } else {
            statusCode = 400;
            jsonResponse = makeErrorResponse(
                "JSON должен содержать одно из полей: \"cmd\" или \"exp\"");
        }

        std::string response = buildHttpResponse(statusCode, jsonResponse);

        ssize_t total_sent = 0;
        while (total_sent < static_cast<ssize_t>(response.size())) {
            ssize_t sent = send(client_fd,
                                response.data() + total_sent,
                                response.size() - total_sent,
                                0);
            if (sent <= 0) {
                perror("send");
                break;
            }
            total_sent += sent;
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}