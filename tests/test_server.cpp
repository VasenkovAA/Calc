#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <cmath>

// Подключаем код сервера, но переименовываем main
#define main http_server_program_main
#include "http_calc_server.cpp"
#undef main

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

inline bool almostEqual(double a, double b, double eps = 1e-12) {
    return std::fabs(a - b) < eps;
}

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

// -------------------- Тесты утилит --------------------

bool test_trim_basic() {
    ASSERT_EQ_STR("abc", trim("  abc  "));
    ASSERT_EQ_STR("abc", trim("\n\tabc\r\n"));
    ASSERT_EQ_STR("", trim("   \t\n"));
    return true;
}

bool test_escapeJsonString_server() {
    std::string in = "a\"b\\c\n\r\t";
    std::string out = escapeJsonString(in);
    ASSERT_EQ_STR("a\\\"b\\\\c\\n\\r\\t", out);
    return true;
}

// -------------------- Тесты JSON-разбора запроса --------------------

bool test_parseRequestJson_cmd() {
    std::string body = R"({"cmd":"echo","user":"bob"})";
    ParsedRequest req = parseRequestJson(body);
    ASSERT_TRUE(req.error.empty());
    ASSERT_TRUE(req.type == RequestType::Cmd);
    ASSERT_EQ_STR("echo", req.cmd);
    ASSERT_TRUE(req.hasUser);
    ASSERT_EQ_STR("bob", req.user);
    return true;
}

bool test_parseRequestJson_exp_with_user() {
    std::string body = R"({"user":"alice","exp":"1+2"})";
    ParsedRequest req = parseRequestJson(body);
    ASSERT_TRUE(req.error.empty());
    ASSERT_TRUE(req.type == RequestType::Exp);
    ASSERT_EQ_STR("1+2", req.expression);
    ASSERT_TRUE(req.hasUser);
    ASSERT_EQ_STR("alice", req.user);
    return true;
}

bool test_parseRequestJson_empty_body() {
    ParsedRequest req = parseRequestJson("   ");
    ASSERT_TRUE(!req.error.empty());
    ASSERT_TRUE(req.error.find("Пустое тело запроса") != std::string::npos);
    return true;
}

bool test_parseRequestJson_both_cmd_and_exp() {
    std::string body = R"({"cmd":"a","exp":"b"})";
    ParsedRequest req = parseRequestJson(body);
    ASSERT_TRUE(!req.error.empty());
    ASSERT_TRUE(req.error.find("одновременно") != std::string::npos);
    return true;
}

bool test_parseRequestJson_invalid_json_missing_colon() {
    std::string body = R"({"cmd" "echo"})";
    ParsedRequest req = parseRequestJson(body);
    ASSERT_TRUE(!req.error.empty());
    ASSERT_TRUE(req.error.find("пропущен ':'") != std::string::npos);
    return true;
}

// -------------------- Тесты формирования ответов --------------------

bool test_buildHttpResponse_and_bodies() {
    std::string body = R"({"res":1})";
    std::string resp = buildHttpResponse(200, body);

    ASSERT_TRUE(resp.find("HTTP/1.1 200 OK\r\n") == 0);
    ASSERT_TRUE(resp.find("Content-Type: application/json; charset=utf-8\r\n") != std::string::npos);
    ASSERT_TRUE(resp.find("\r\n\r\n") != std::string::npos);

    std::size_t pos = resp.find("\r\n\r\n");
    std::string respBody = resp.substr(pos + 4);
    ASSERT_EQ_STR(body, respBody);

    // Content-Length
    std::size_t clPos = resp.find("Content-Length:");
    ASSERT_TRUE(clPos != std::string::npos);
    std::size_t endLine = resp.find("\r\n", clPos);
    std::string clLine = resp.substr(clPos, endLine - clPos);
    std::size_t colonPos = clLine.find(':');
    std::string lenStr = clLine.substr(colonPos + 1);
    lenStr.erase(0, lenStr.find_first_not_of(' '));
    ASSERT_TRUE(std::stoul(lenStr) == body.size());

    return true;
}

bool test_makeSuccessCmdResponse() {
    std::string body = makeSuccessCmdResponse("echo \"hi\"");
    ASSERT_EQ_STR("{ \"res\": \"echo \\\"hi\\\"\" }", body);
    return true;
}

bool test_makeSuccessExpResponse_trailing_zeros() {
    std::string body1 = makeSuccessExpResponse(1.5);
    ASSERT_EQ_STR("{ \"res\": 1.5 }", body1);

    std::string body2 = makeSuccessExpResponse(2.0);
    ASSERT_EQ_STR("{ \"res\": 2 }", body2);

    std::string body3 = makeSuccessExpResponse(0.0);
    ASSERT_EQ_STR("{ \"res\": 0 }", body3);

    return true;
}

bool test_makeErrorResponse() {
    std::string body = makeErrorResponse("err\nmsg");
    ASSERT_EQ_STR("{ \"err\": \"err\\nmsg\" }", body);
    return true;
}

// -------------------- Тесты парсера выражений --------------------

bool test_Parser_simple_expression() {
    CalcState st;
    Parser p("1 + 2*3", st);
    Parser::Result r = p.parse();
    ASSERT_TRUE(r.hasValue);
    ASSERT_TRUE(almostEqual(r.value, 7.0));
    return true;
}

bool test_Parser_assignment_and_variables() {
    CalcState st;
    Parser p("x=2; x+5", st);
    Parser::Result r = p.parse();
    ASSERT_TRUE(r.hasValue);
    ASSERT_TRUE(almostEqual(r.value, 7.0));
    auto it = st.vars.find("x");
    ASSERT_TRUE(it != st.vars.end());
    ASSERT_TRUE(almostEqual(it->second, 2.0));
    return true;
}

bool test_Parser_unknown_variable() {
    CalcState st;
    return expectThrowContains("Unknown variable", [&]() {
        Parser p("x+1", st);
        (void)p.parse();
    });
}

bool test_Parser_division_by_zero() {
    CalcState st;
    return expectThrowContains("Деление на ноль", [&]() {
        Parser p("1/0", st);
        (void)p.parse();
    });
}

bool test_Parser_empty_expression() {
    CalcState st;
    return expectThrowContains("Пустое выражение", [&]() {
        Parser p("   ", st);
        (void)p.parse();
    });
}

// -------------------- Тесты getSession --------------------

bool test_getSession_default_and_user() {
    ParsedRequest r1;  // hasUser=false
    CalcState& s1 = getSession(r1);
    CalcState& s2 = getSession(r1);
    ASSERT_TRUE(&s1 == &s2); // default сессия одна и та же

    ParsedRequest ru;
    ru.hasUser = true;
    ru.user = "alice";
    CalcState& su1 = getSession(ru);
    CalcState& su2 = getSession(ru);
    ASSERT_TRUE(&su1 == &su2); // одна и та же сессия пользователя

    ParsedRequest ru2;
    ru2.hasUser = true;
    ru2.user = "bob";
    CalcState& sb = getSession(ru2);

    ASSERT_TRUE(&sb != &su1); // другая сессия для другого пользователя
    return true;
}

// -------------------- Точка входа тестов --------------------

int main() {
    std::vector<TestCase> tests = {
        {"trim_basic",                          test_trim_basic},
        {"escapeJsonString_server",             test_escapeJsonString_server},
        {"parseRequestJson_cmd",                test_parseRequestJson_cmd},
        {"parseRequestJson_exp_with_user",      test_parseRequestJson_exp_with_user},
        {"parseRequestJson_empty_body",         test_parseRequestJson_empty_body},
        {"parseRequestJson_both_cmd_and_exp",   test_parseRequestJson_both_cmd_and_exp},
        {"parseRequestJson_invalid_json",       test_parseRequestJson_invalid_json_missing_colon},
        {"buildHttpResponse_and_bodies",        test_buildHttpResponse_and_bodies},
        {"makeSuccessCmdResponse",              test_makeSuccessCmdResponse},
        {"makeSuccessExpResponse_trailing_zeros", test_makeSuccessExpResponse_trailing_zeros},
        {"makeErrorResponse",                   test_makeErrorResponse},
        {"Parser_simple_expression",            test_Parser_simple_expression},
        {"Parser_assignment_and_variables",     test_Parser_assignment_and_variables},
        {"Parser_unknown_variable",             test_Parser_unknown_variable},
        {"Parser_division_by_zero",             test_Parser_division_by_zero},
        {"Parser_empty_expression",             test_Parser_empty_expression},
        {"getSession_default_and_user",         test_getSession_default_and_user},
    };

    int failed = 0;
    for (const auto& t : tests) {
        bool ok = t.func();
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << t.name << "\n";
        if (!ok) {
            ++failed;
        }
    }

    std::cout << "Server tests: " << tests.size()
              << ", failed: " << failed << "\n";

    return failed == 0 ? 0 : 1;
}