#include "basic.hpp"

#include <cctype>
#include <limits>
#include <unordered_set>

namespace basic {
namespace {
[[noreturn]] void syntax() { throw std::runtime_error("SYNTAX ERROR"); }

const std::unordered_set<std::string> keywords{
    "REM", "LET", "PRINT", "INPUT", "END", "GOTO", "IF", "THEN",
    "RUN", "LIST", "CLEAR", "QUIT", "HELP", "INDENT", "DEDENT"};

class Parser {
    std::vector<std::string> tokens_;
    std::size_t position_ = 0;

    std::string peek() const {
        return position_ < tokens_.size() ? tokens_[position_] : "";
    }
    std::string take() {
        if (position_ == tokens_.size()) syntax();
        return tokens_[position_++];
    }
    void expect(const std::string& token) { if (take() != token) syntax(); }
    static bool digit(const std::string& token) {
        return !token.empty() && std::isdigit(static_cast<unsigned char>(token[0]));
    }
    static bool identifier(const std::string& token) {
        return !token.empty() && std::isalpha(static_cast<unsigned char>(token[0]))
               && !keywords.count(token);
    }
    int number() {
        const auto token = take();
        if (!digit(token)) syntax();
        std::int64_t value = 0;
        for (char ch : token) {
            value = value * 10 + ch - '0';
            if (value > std::numeric_limits<Integer>::max()) syntax();
        }
        return static_cast<int>(value);
    }
    std::string variable() {
        auto token = take();
        if (!identifier(token)) syntax();
        return token;
    }
    static int precedence(const std::string& token) {
        if (token == "+" || token == "-") return 1;
        if (token == "*" || token == "/") return 2;
        return 0;
    }
    std::unique_ptr<Expression> expression(int minimum = 1) {
        auto left = std::make_unique<Expression>();
        if (digit(peek())) {
            left->kind = Expression::Kind::Constant;
            left->value = number();
        } else if (identifier(peek())) {
            left->kind = Expression::Kind::Variable;
            left->name = take();
        } else if (peek() == "(") {
            take();
            left = expression();
            expect(")");
        } else {
            syntax();
        }
        while (precedence(peek()) >= minimum) {
            const auto op = take();
            auto node = std::make_unique<Expression>();
            node->kind = Expression::Kind::Binary;
            node->op = op[0];
            node->left = std::move(left);
            node->right = expression(precedence(op) + 1);
            left = std::move(node);
        }
        return left;
    }

public:
    explicit Parser(const std::string& source) {
        for (std::size_t i = 0; i < source.size();) {
            unsigned char ch = source[i];
            if (std::isspace(ch)) { ++i; continue; }
            const auto start = i++;
            if (std::isalpha(ch)) {
                while (i < source.size() && std::isalpha(static_cast<unsigned char>(source[i]))) ++i;
            } else if (std::isdigit(ch)) {
                while (i < source.size() && std::isdigit(static_cast<unsigned char>(source[i]))) ++i;
            } else if (std::string("+-*/=<>()").find(ch) == std::string::npos) {
                syntax();
            }
            tokens_.push_back(source.substr(start, i - start));
            if (tokens_.back() == "REM") break;
        }
    }
    ParsedLine parseLine(const std::string& source) {
        ParsedLine result;
        if (digit(peek())) result.number = number();
        if (peek().empty()) return result;
        Statement statement;
        statement.source = source;
        statement.command = take();
        const auto& command = statement.command;
        if (command == "LET") {
            statement.variable = variable();
            expect("=");
            statement.first = expression();
        } else if (command == "PRINT") {
            statement.first = expression();
        } else if (command == "INPUT") {
            statement.variable = variable();
        } else if (command == "GOTO") {
            statement.target = number();
        } else if (command == "IF") {
            statement.first = expression();
            const auto comparison = take();
            if (comparison != "=" && comparison != "<" && comparison != ">") syntax();
            statement.comparison = comparison[0];
            statement.second = expression();
            expect("THEN");
            statement.target = number();
        } else if (!keywords.count(command) || command == "THEN") {
            syntax();
        }
        if (!peek().empty()) syntax();
        const bool control = command == "RUN" || command == "LIST" || command == "CLEAR"
                             || command == "QUIT" || command == "HELP";
        const bool programOnly = command == "IF" || command == "GOTO"
                                 || command == "END" || command == "REM";
        if ((result.number && control) || (!result.number && programOnly)) syntax();
        result.statement = std::move(statement);
        return result;
    }
};
}  // namespace

ParsedLine parse(const std::string& source) { return Parser(source).parseLine(source); }
}  // namespace basic
