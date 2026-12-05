#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Value {
    bool isArray = false;
    long long number = 0;
    std::vector<Value> items;

    static Value scalar(long long value) {
        Value result;
        result.number = value;
        return result;
    }

    static Value array(std::vector<Value> values) {
        Value result;
        result.isArray = true;
        result.items = std::move(values);
        return result;
    }
};

enum class Kind {
    Identifier, Number, Assign, Dollar, Plus, Minus, Star, Slash,
    LeftParen, RightParen, Comma, Newline, End
};

struct Token {
    Kind kind;
    std::string text;
    std::size_t line;
    std::size_t column;
};

class Lexer {
public:
    explicit Lexer(std::string source) : source_(std::move(source)) {}

    std::vector<Token> scan() {
        std::vector<Token> result;
        while (position_ < source_.size()) {
            const char ch = source_[position_];
            if (ch == ' ' || ch == '\t' || ch == '\r') {
                advance();
            } else if (ch == '#') {
                while (position_ < source_.size() && peek(0) != '\n') advance();
            } else if (ch == '\n') {
                result.push_back(make(Kind::Newline, "\\n"));
                advance();
                ++line_;
                column_ = 1;
            } else if (isIdentifierStart(ch)) {
                result.push_back(readIdentifier());
            } else if (std::isdigit(static_cast<unsigned char>(ch))) {
                result.push_back(readNumber());
            } else if (ch == '<' && peek(1) == '-') {
                result.push_back(make(Kind::Assign, "<-"));
                advance(); advance();
            } else {
                const Kind kind = punctuation(ch);
                result.push_back(make(kind, std::string(1, ch)));
                advance();
            }
        }
        result.push_back(Token{Kind::End, "", line_, column_});
        return result;
    }

private:
    std::string source_;
    std::size_t position_ = 0;
    std::size_t line_ = 1;
    std::size_t column_ = 1;

    static bool isIdentifierStart(char ch) {
        return ch == '_' || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
    }

    static bool isIdentifierPart(char ch) {
        return isIdentifierStart(ch) || (ch >= 'a' && ch <= 'z') ||
               std::isdigit(static_cast<unsigned char>(ch));
    }

    char peek(std::size_t offset) const {
        const auto index = position_ + offset;
        return index < source_.size() ? source_[index] : '\0';
    }

    void advance() {
        ++position_;
        ++column_;
    }

    Token make(Kind kind, std::string text) const {
        return Token{kind, std::move(text), line_, column_};
    }

    Token readIdentifier() {
        const auto start = position_;
        const auto startColumn = column_;
        while (isIdentifierPart(peek(0))) advance();
        return Token{Kind::Identifier, source_.substr(start, position_ - start),
                     line_, startColumn};
    }

    Token readNumber() {
        const auto start = position_;
        const auto startColumn = column_;
        while (std::isalnum(static_cast<unsigned char>(peek(0)))) advance();
        return Token{Kind::Number, source_.substr(start, position_ - start),
                     line_, startColumn};
    }

    static Kind punctuation(char ch) {
        switch (ch) {
            case '$': return Kind::Dollar;
            case '+': return Kind::Plus;
            case '-': return Kind::Minus;
            case '*': return Kind::Star;
            case '/': return Kind::Slash;
            case '(': return Kind::LeftParen;
            case ')': return Kind::RightParen;
            case ',': return Kind::Comma;
            default: throw std::runtime_error("недопустимый символ: '" +
                                               std::string(1, ch) + "'");
        }
    }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    std::map<std::string, Value> parse() {
        while (!check(Kind::End)) {
            skipNewlines();
            if (check(Kind::End)) break;
            const Token name = expect(Kind::Identifier, "ожидалось имя константы");
            if (!validConstantName(name.text)) {
                fail(name,
                     "имя должно начинаться с _ или заглавной латинской буквы");
            }
            if (constants_.count(name.text)) {
                fail(name, "константа уже объявлена: " + name.text);
            }
            expect(Kind::Assign, "после имени ожидается оператор <-");
            Value value = parseValue();
            if (!check(Kind::Newline) && !check(Kind::End))
                fail(current(), "лишние символы после значения");
            constants_.emplace(name.text, std::move(value));
            skipNewlines();
        }
        return constants_;
    }

private:
    std::vector<Token> tokens_;
    std::size_t position_ = 0;
    std::map<std::string, Value> constants_;

    const Token& current() const { return tokens_[position_]; }
    bool check(Kind kind) const { return current().kind == kind; }
    Token take() { return tokens_[position_++]; }

    Token expect(Kind kind, const std::string& message) {
        if (!check(kind)) fail(current(), message);
        return take();
    }

    [[noreturn]] static void fail(const Token& token, const std::string& message) {
        throw std::runtime_error("строка " + std::to_string(token.line) +
                                 ", столбец " + std::to_string(token.column) +
                                 ": " + message);
    }

    void skipNewlines() {
        while (check(Kind::Newline)) take();
    }

    static bool validConstantName(const std::string& name) {
        if (name.empty() || !(name[0] == '_' || (name[0] >= 'A' && name[0] <= 'Z'))) return false;
        for (char ch : name) {
            if (!(ch == '_' || (ch >= 'A' && ch <= 'Z') ||
                  (ch >= 'a' && ch <= 'z') || std::isdigit(static_cast<unsigned char>(ch))))
                return false;
        }
        return true;
    }

    Value parseValue() {
        skipNewlines();
        if (check(Kind::LeftParen)) return parseArray();
        if (check(Kind::Dollar)) return parseExpression();
        if (check(Kind::Number)) return parseNumber(take());
        if (check(Kind::Identifier)) return lookup(take());
        fail(current(),
             "ожидалось число, массив или выражение между знаками $");
    }

    Value parseArray() {
        expect(Kind::LeftParen, "ожидалась (");
        skipNewlines();
        std::vector<Value> items;
        if (check(Kind::RightParen)) {
            take();
            return Value::array(std::move(items));
        }
        while (true) {
            items.push_back(parseValue());
            skipNewlines();
            if (check(Kind::RightParen)) {
                take();
                break;
            }
            expect(Kind::Comma,
                   "между элементами массива ожидается запятая");
            skipNewlines();
            if (check(Kind::RightParen)) {
                fail(current(), "после запятой ожидается значение");
            }
        }
        return Value::array(std::move(items));
    }

    Value parseExpression() {
        expect(Kind::Dollar, "ожидался знак $");
        skipNewlines();
        const Token operation = take();
        if (operation.kind == Kind::Identifier && operation.text == "max") {
            const bool hasParentheses = check(Kind::LeftParen);
            if (hasParentheses) take();
            const long long first = parseExpressionOperand().number;
            if (hasParentheses) {
                expect(Kind::Comma, "в max() между аргументами нужна запятая");
            }
            const long long second = parseExpressionOperand().number;
            if (hasParentheses) {
                expect(Kind::RightParen, "в max() ожидалась закрывающая скобка");
            }
            skipNewlines();
            expect(Kind::Dollar, "выражение должно завершаться знаком $");
            return Value::scalar(std::max(first, second));
        }

        const long long left = parseExpressionOperand().number;
        const long long right = parseExpressionOperand().number;
        skipNewlines();
        expect(Kind::Dollar, "выражение должно завершаться знаком $");
        switch (operation.kind) {
            case Kind::Plus: return checked(left, right, '+', operation);
            case Kind::Minus: return checked(left, right, '-', operation);
            case Kind::Star: return checked(left, right, '*', operation);
            case Kind::Slash:
                if (right == 0) fail(operation, "деление на ноль");
                if (left == std::numeric_limits<long long>::min() && right == -1)
                    fail(operation, "переполнение целого числа");
                return Value::scalar(left / right);
            default: fail(operation, "ожидалась операция +, -, *, / или max");
        }
    }

    Value parseExpressionOperand() {
        skipNewlines();
        if (check(Kind::Dollar)) return parseExpression();
        if (check(Kind::Number)) return parseNumber(take());
        if (check(Kind::Identifier)) return lookup(take());
        fail(current(),
             "ожидалось число, имя константы или вложенное выражение");
    }

    Value parseNumber(const Token& token) const {
        if (token.text.size() < 3 || token.text[0] != '0' ||
            (token.text[1] != 'o' && token.text[1] != 'O'))
            fail(token,
                 "число должно быть записано в восьмеричной форме "
                 "0o...");
        long long value = 0;
        for (std::size_t i = 2; i < token.text.size(); ++i) {
            const char digit = token.text[i];
            if (digit < '0' || digit > '7') {
                fail(token, "в восьмеричном числе допустимы цифры 0-7");
            }
            const int part = digit - '0';
            if (value > (std::numeric_limits<long long>::max() - part) / 8)
                fail(token, "слишком большое целое число");
            value = value * 8 + part;
        }
        return Value::scalar(value);
    }

    Value lookup(const Token& name) const {
        const auto it = constants_.find(name.text);
        if (it == constants_.end()) fail(name, "неизвестная константа: " + name.text);
        if (it->second.isArray) {
            fail(name,
                 "массив нельзя использовать в арифметическом "
                 "выражении");
        }
        return it->second;
    }

    static Value checked(long long a, long long b, char op, const Token& token) {
        long long result = 0;
        bool overflow = false;
        switch (op) {
            case '+': overflow = __builtin_add_overflow(a, b, &result); break;
            case '-': overflow = __builtin_sub_overflow(a, b, &result); break;
            case '*': overflow = __builtin_mul_overflow(a, b, &result); break;
            default: break;
        }
        if (overflow) fail(token, "переполнение целого числа");
        return Value::scalar(result);
    }
};

void writeValue(std::ostream& out, const Value& value, int indent) {
    const std::string padding(static_cast<std::size_t>(indent), ' ');
    if (!value.isArray) {
        out << padding << "<value>" << value.number << "</value>\n";
        return;
    }
    out << padding << "<array>\n";
    for (const Value& item : value.items) {
        out << padding << "  <item>\n";
        writeValue(out, item, indent + 4);
        out << padding << "  </item>\n";
    }
    out << padding << "</array>\n";
}

void writeXml(std::ostream& out, const std::map<std::string, Value>& constants) {
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<config>\n";
    for (const auto& entry : constants) {
        out << "  <constant name=\"" << entry.first << "\">\n";
        writeValue(out, entry.second, 4);
        out << "  </constant>\n";
    }
    out << "</config>\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3 || std::string(argv[1]) != "-o") {
        std::cerr << "Использование: " << argv[0] << " -o <путь-к-xml> < input.conf\n";
        return 2;
    }

    try {
        std::ostringstream input;
        input << std::cin.rdbuf();
        Parser parser(Lexer(input.str()).scan());
        const auto constants = parser.parse();

        std::ofstream output(argv[2]);
        if (!output) {
            throw std::runtime_error("не удалось открыть выходной файл: " +
                                     std::string(argv[2]));
        }
        writeXml(output, constants);
        if (!output) throw std::runtime_error("ошибка записи XML-файла");
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
