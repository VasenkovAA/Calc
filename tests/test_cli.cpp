#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <cmath>

// Подключаем код клиента, но переименовываем main,
// чтобы он не конфликтовал с тестовым main.
#define main cli_client_program_main
#include "cli_client.cpp"
#undef main

// -------------------- Простейший фреймворк тестов --------------------

struct TestCase {
    const char* name;
    bool (*func)();
};

#define ASSERT_TRUE(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "Assertion failed: " #cond \
                      << " in " << __func__ \
                      << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
            return false; \
        } \
    } while (0)

#define ASSERT_EQ_STR(exp, got) \
    do { \
        if ((exp) != (got)) { \
            std::cerr << "Assertion failed in " << __func__ \
                      << ": expected \"" << (exp) \
                      << "\", got \"" << (got) << "\"\n"; \
            return false; \
        } \
    } while (0)

template <typename F>
bool expectThrowContains(const std::string& substr, F&& f) {
    try {
        f();
        std::cerr << "Expected exception containing \"" << substr
                  << "\", but nothing was thrown in " << __func__ << "\n";
        return false;
    } catch (const std::exception& ex) {
        if (std::string(ex.what()).find(substr) == std::string::npos) {
            std::cerr << "Exception message mismatch in " << __func__
                      << ": expected to contain \"" << substr
                      << "\", got \"" << ex.what() << "\"\n";
            return false;
        }
        return true;
    }
}

// Вспомогательная функция для удобного вызова parseArgs
Options runParse(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    argv.reserve(args.size());
    for (auto& s : args) {
        argv.push_back(const_cast<char*>(s.c_str()));
    }
    return parseArgs(static_cast<int>(argv.size()), argv.data());
}

// -------------------- Тесты --------------------

bool test_escapeJsonString_basic() {
    std::string in = "a\"b\\c\n\r\t";
    std::string out = escapeJsonString(in);
    ASSERT_EQ_STR("a\\\"b\\\\c\\n\\r\\t", out);
    return true;
}

bool test_parseArgs_cmd_no_user() {
    std::vector<std::string> args = {"prog", "-c", "echo", "hello"};
    Options opt = runParse(args);
    ASSERT_TRUE(opt.isCmd);
    ASSERT_TRUE(!opt.isExp);
    ASSERT_EQ_STR("", opt.user);
    ASSERT_EQ_STR("echo hello", opt.payload);
    return true;
}

bool test_parseArgs_exp_with_user() {
    std::vector<std::string> args = {"prog", "-u", "alice", "-e", "1", "+", "2"};
    Options opt = runParse(args);
    ASSERT_TRUE(!opt.isCmd);
    ASSERT_TRUE(opt.isExp);
    ASSERT_EQ_STR("alice", opt.user);
    ASSERT_EQ_STR("1 + 2", opt.payload);
    return true;
}

bool test_parseArgs_unknown_flag() {
    std::vector<std::string> args = {"prog", "-x", "123"};
    return expectThrowContains("Неизвестный флаг", [&]() {
        (void)runParse(args);
    });
}

bool test_parseArgs_missing_payload() {
    std::vector<std::string> args = {"prog", "-c"};
    return expectThrowContains("Недостаточно аргументов", [&]() {
        (void)runParse(args);
    });
}

bool test_buildJsonBody_cmd_with_user() {
    Options opt;
    opt.isCmd = true;
    opt.payload = "echo hi";
    opt.user = "bob";

    std::string body = buildJsonBody(opt);
    ASSERT_EQ_STR("{ \"user\": \"bob\", \"cmd\": \"echo hi\" }", body);
    return true;
}

bool test_buildJsonBody_exp_no_user() {
    Options opt;
    opt.isExp = true;
    opt.payload = "2+2";

    std::string body = buildJsonBody(opt);
    ASSERT_EQ_STR("{ \"exp\": \"2+2\" }", body);
    return true;
}

bool test_buildHttpRequest_has_headers_and_body() {
    std::string jsonBody = "{ \"exp\": \"1+2\" }";
    std::string req = buildHttpRequest(jsonBody);

    ASSERT_TRUE(req.find("POST / HTTP/1.1\r\n") == 0);
    ASSERT_TRUE(req.find("Host: 127.0.0.1:8080\r\n") != std::string::npos);
    ASSERT_TRUE(req.find("Content-Type: application/json\r\n") != std::string::npos);
    ASSERT_TRUE(req.find("\r\n\r\n") != std::string::npos);

    std::size_t pos = req.find("\r\n\r\n");
    std::string body = req.substr(pos + 4);
    ASSERT_EQ_STR(jsonBody, body);

    // Проверяем Content-Length
    std::size_t clPos = req.find("Content-Length:");
    ASSERT_TRUE(clPos != std::string::npos);
    std::size_t endLine = req.find("\r\n", clPos);
    std::string clLine = req.substr(clPos, endLine - clPos);
    std::size_t colonPos = clLine.find(':');
    std::string lenStr = clLine.substr(colonPos + 1);
    // trim пробелы
    lenStr.erase(0, lenStr.find_first_not_of(' '));
    ASSERT_TRUE(std::stoul(lenStr) == jsonBody.size());

    return true;
}

bool test_findJsonStringField_found_and_not_found() {
    std::string body = R"({"err":"bad","res":1})";
    std::string value;
    ASSERT_TRUE(findJsonStringField(body, "err", value));
    ASSERT_EQ_STR("bad", value);
    ASSERT_TRUE(!findJsonStringField(body, "missing", value));
    return true;
}

bool test_findJsonRes_string_and_number() {
    {
        std::string body = R"({"res": "ok"})";
        std::string value;
        bool isString = false;
        ASSERT_TRUE(findJsonRes(body, value, isString));
        ASSERT_TRUE(isString);
        ASSERT_EQ_STR("ok", value);
    }
    {
        std::string body = R"({"res":  12.5 })";
        std::string value;
        bool isString = true;
        ASSERT_TRUE(findJsonRes(body, value, isString));
        ASSERT_TRUE(!isString);
        ASSERT_EQ_STR("12.5", value);
    }
    {
        std::string body = R"({"other": 1})";
        std::string value;
        bool isString = false;
        ASSERT_TRUE(!findJsonRes(body, value, isString));
    }
    return true;
}

// -------------------- Точка входа тестов --------------------

int main() {
    std::vector<TestCase> tests = {
        {"escapeJsonString_basic",          test_escapeJsonString_basic},
        {"parseArgs_cmd_no_user",           test_parseArgs_cmd_no_user},
        {"parseArgs_exp_with_user",         test_parseArgs_exp_with_user},
        {"parseArgs_unknown_flag",          test_parseArgs_unknown_flag},
        {"parseArgs_missing_payload",       test_parseArgs_missing_payload},
        {"buildJsonBody_cmd_with_user",     test_buildJsonBody_cmd_with_user},
        {"buildJsonBody_exp_no_user",       test_buildJsonBody_exp_no_user},
        {"buildHttpRequest_has_headers",    test_buildHttpRequest_has_headers_and_body},
        {"findJsonStringField_basic",       test_findJsonStringField_found_and_not_found},
        {"findJsonRes_string_and_number",   test_findJsonRes_string_and_number},
    };

    int failed = 0;
    for (const auto& t : tests) {
        bool ok = t.func();
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << t.name << "\n";
        if (!ok) {
            ++failed;
        }
    }

    std::cout << "CLI tests: " << tests.size()
              << ", failed: " << failed << "\n";

    return failed == 0 ? 0 : 1;
}