#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cctype>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

constexpr const char* DEFAULT_HOST = "127.0.0.1";
constexpr int DEFAULT_PORT = 8080;
constexpr size_t BUF_SIZE = 4096;

// ======================== Вспомогательные функции ========================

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

void printUsage(const char* prog) {
    std::cerr
        << "Usage:\n"
        << "  " << prog << " -c <text>\n"
        << "  " << prog << " -e <expr ...>\n"
        << "  " << prog << " -u <user> -c <text>\n"
        << "  " << prog << " -u <user> -e <expr ...>\n\n"
        << "Examples:\n"
        << "  " << prog << " -c echo\n"
        << "  " << prog << " -e 2 + 2\n"
        << "  " << prog << " -u student -e \"pi=3.14\"\n"
        << "  " << prog << " -u student -c clean\n";
}

struct Options {
    bool isCmd = false;
    bool isExp = false;
    std::string payload;
    std::string user;
};

Options parseArgs(int argc, char** argv) {
    Options opt;

    if (argc < 3) {
        throw std::runtime_error("Недостаточно аргументов");
    }

    int idx = 1;

    std::string firstFlag = argv[idx];
    if (firstFlag == "-u" || firstFlag == "--user") {
        if (argc < 5) {
            throw std::runtime_error("Ожидалось: -u <user> -e|-c <...>");
        }
        opt.user = argv[idx + 1];
        idx += 2;
        if (idx >= argc) {
            throw std::runtime_error("Ожидался флаг -c или -e после -u <user>");
        }
    }

    std::string flag = argv[idx];
    if (flag == "-c" || flag == "--cmd") {
        opt.isCmd = true;
    } else if (flag == "-e" || flag == "--exp") {
        opt.isExp = true;
    } else {
        throw std::runtime_error("Неизвестный флаг: " + flag);
    }

    int payloadStart = idx + 1;
    if (payloadStart >= argc) {
        throw std::runtime_error("Не указано значение после флага " + flag);
    }

    std::ostringstream payload;
    for (int i = payloadStart; i < argc; ++i) {
        if (i > payloadStart) payload << ' ';
        payload << argv[i];
    }
    opt.payload = payload.str();

    return opt;
}

std::string buildJsonBody(const Options& opt) {
    std::ostringstream oss;
    oss << "{ ";

    bool first = true;
    if (!opt.user.empty()) {
        oss << "\"user\": \"" << escapeJsonString(opt.user) << "\"";
        first = false;
    }

    if (opt.isCmd) {
        if (!first) oss << ", ";
        oss << "\"cmd\": \"" << escapeJsonString(opt.payload) << "\"";
    } else if (opt.isExp) {
        if (!first) oss << ", ";
        oss << "\"exp\": \"" << escapeJsonString(opt.payload) << "\"";
    } else {
        throw std::runtime_error("Ни один из режимов (-c/-e) не выбран");
    }

    oss << " }";
    return oss.str();
}

std::string buildHttpRequest(const std::string& jsonBody) {
    std::ostringstream req;
    req << "POST / HTTP/1.1\r\n"
        << "Host: " << DEFAULT_HOST << ":" << DEFAULT_PORT << "\r\n"
        << "User-Agent: calc-cli/1.0\r\n"
        << "Content-Type: application/json\r\n"
        << "Content-Length: " << jsonBody.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << jsonBody;
    return req.str();
}

std::string sendHttpRequest(const std::string& request) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        throw std::runtime_error(std::string("socket failed: ") + std::strerror(errno));
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(DEFAULT_PORT);

    if (inet_pton(AF_INET, DEFAULT_HOST, &addr.sin_addr) <= 0) {
        close(sock);
        throw std::runtime_error("inet_pton failed for host " + std::string(DEFAULT_HOST));
    }

    if (connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        int err = errno;
        close(sock);
        throw std::runtime_error(std::string("connect failed: ") + std::strerror(err));
    }

    ssize_t total_sent = 0;
    const char* data = request.data();
    const ssize_t total_size = static_cast<ssize_t>(request.size());
    while (total_sent < total_size) {
        ssize_t sent = send(sock, data + total_sent, total_size - total_sent, 0);
        if (sent <= 0) {
            int err = errno;
            close(sock);
            throw std::runtime_error(std::string("send failed: ") + std::strerror(err));
        }
        total_sent += sent;
    }

    std::string response;
    char buffer[BUF_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        response.append(buffer, buffer + bytes_read);
    }
    if (bytes_read < 0) {
        int err = errno;
        close(sock);
        throw std::runtime_error(std::string("recv failed: ") + std::strerror(err));
    }

    close(sock);
    return response;
}

// ======================== Простейший разбор JSON-ответа ========================

bool findJsonStringField(const std::string& body,
                         const std::string& key,
                         std::string& value) {
    std::string pattern = "\"" + key + "\"";
    std::size_t keyPos = body.find(pattern);
    if (keyPos == std::string::npos) {
        return false;
    }

    std::size_t colonPos = body.find(':', keyPos + pattern.size());
    if (colonPos == std::string::npos) {
        return false;
    }

    std::size_t startQuote = body.find('"', colonPos);
    if (startQuote == std::string::npos) {
        return false;
    }
    std::size_t endQuote = body.find('"', startQuote + 1);
    if (endQuote == std::string::npos) {
        return false;
    }

    value = body.substr(startQuote + 1, endQuote - startQuote - 1);
    return true;
}

bool findJsonRes(const std::string& body, std::string& value, bool& isString) {
    std::string pattern = "\"res\"";
    std::size_t keyPos = body.find(pattern);
    if (keyPos == std::string::npos) {
        return false;
    }

    std::size_t colonPos = body.find(':', keyPos + pattern.size());
    if (colonPos == std::string::npos) {
        return false;
    }

    std::size_t i = colonPos + 1;
    while (i < body.size() && std::isspace(static_cast<unsigned char>(body[i]))) {
        ++i;
    }
    if (i >= body.size()) return false;

    if (body[i] == '"') {
        isString = true;
        std::size_t startQuote = i + 1;
        std::size_t endQuote = body.find('"', startQuote);
        if (endQuote == std::string::npos) return false;
        value = body.substr(startQuote, endQuote - startQuote);
        return true;
    } else {
        isString = false;
        std::size_t start = i;
        std::size_t j = start;
        while (j < body.size() &&
               !std::isspace(static_cast<unsigned char>(body[j])) &&
               body[j] != ',' && body[j] != '}') {
            ++j;
        }
        if (j == start) return false;
        value = body.substr(start, j - start);
        return true;
    }
}

// ============================== main ==============================

int main(int argc, char** argv) {
    try {
        Options opt = parseArgs(argc, argv);
        std::string jsonBody = buildJsonBody(opt);
        std::string httpReq = buildHttpRequest(jsonBody);
        std::string httpResp = sendHttpRequest(httpReq);

        std::size_t headerEnd = httpResp.find("\r\n\r\n");
        if (headerEnd == std::string::npos) {
            throw std::runtime_error("Некорректный HTTP-ответ (нет разделителя заголовков и тела)");
        }
        std::string body = httpResp.substr(headerEnd + 4);

        std::string errorMsg;
        if (findJsonStringField(body, "err", errorMsg) ||
            findJsonStringField(body, "error", errorMsg)) {
            std::cerr << "error: " << errorMsg << "\n";
            return 1;
        }

        std::string resValue;
        bool isString = false;
        if (findJsonRes(body, resValue, isString)) {
            std::cout << resValue << "\n";
            return 0;
        }
        return 0;

    } catch (const std::exception& ex) {
        printUsage(argv[0]);
        std::cerr << "Ошибка: " << ex.what() << "\n";
        return 1;
    }
}