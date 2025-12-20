#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>

class Parser {
public:
    explicit Parser(const std::string& input) : s(input), pos(0) {}

    double parse() {
        double value = parseExpression();
        skipSpaces();
        if (pos != s.size()) {
            throw std::runtime_error("Лишние символы в конце выражения");
        }
        return value;
    }

private:
    const std::string s;
    std::size_t pos;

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

    // expression := term { ('+' | '-') term }
    double parseExpression() {
        double value = parseTerm();
        while (true) {
            skipSpaces();
            char op = peek();
            if (op == '+' || op == '-') {
                get(); // consume op
                double rhs = parseTerm();
                if (op == '+') value += rhs;
                else value -= rhs;
            } else {
                break;
            }
        }
        return value;
    }

    // term := factor { ('*' | '/') factor }
    double parseTerm() {
        double value = parseFactor();
        while (true) {
            skipSpaces();
            char op = peek();
            if (op == '*' || op == '/') {
                get(); // consume op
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

    // factor := number | '(' expression ')' | ('+' | '-') factor
    double parseFactor() {
        skipSpaces();
        char c = peek();

        // Унарный плюс/минус
        if (c == '+' || c == '-') {
            get(); // consume sign
            double value = parseFactor();
            return (c == '-') ? -value : value;
        }

        if (c == '(') {
            get(); // consume '('
            double value = parseExpression();
            skipSpaces();
            if (peek() != ')') {
                throw std::runtime_error("Ожидалась закрывающая скобка ')'");
            }
            get(); // consume ')'
            return value;
        }

        return parseNumber();
    }

    double parseNumber() {
        skipSpaces();
        std::size_t start = pos;

        // Цифры до точки
        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            get();
        }

        // Десятичная точка и цифры после неё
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

int main() {
    std::cout << "Простой C++ калькулятор (+ - * /, скобки). "
                 "Вводите по одному выражению в строке, Ctrl+D/Ctrl+Z для выхода.\n";

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) {
            break; // EOF
        }

        // Пропускаем пустые строки
        bool onlySpaces = true;
        for (char c : line) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                onlySpaces = false;
                break;
            }
        }
        if (onlySpaces) continue;

        try {
            Parser p(line);
            double result = p.parse();
            std::cout << "= " << result << "\n";
        } catch (const std::exception& ex) {
            std::cerr << "Ошибка: " << ex.what() << "\n";
        }
    }

    return 0;
}