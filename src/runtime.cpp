#include "basic.hpp"

#include <iostream>
#include <sstream>

namespace basic {
Integer Expression::evaluate(const Scopes& scopes) const {
    if (kind == Kind::Constant) return value;
    if (kind == Kind::Variable) {
        for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
            auto found = scope->find(name);
            if (found != scope->end()) return found->second;
        }
        throw std::runtime_error("VARIABLE NOT DEFINED");
    }
    const std::int64_t a = left->evaluate(scopes);
    const std::int64_t b = right->evaluate(scopes);
    switch (op) {
        case '+': return static_cast<Integer>(a + b);
        case '-': return static_cast<Integer>(a - b);
        case '*': return static_cast<Integer>(a * b);
        case '/':
            if (b == 0) throw std::runtime_error("DIVIDE BY ZERO");
            return static_cast<Integer>(a / b);
    }
    throw std::runtime_error("SYNTAX ERROR");
}

std::optional<int> Runtime::execute(const Statement& statement) {
    const auto& command = statement.command;
    if (command == "LET") {
        const auto value = statement.first->evaluate(scopes_);
        scopes_.back()[statement.variable] = value;
    } else if (command == "PRINT") {
        const auto value = statement.first->evaluate(scopes_);
        std::cout << value << '\n';
    } else if (command == "INPUT") {
        std::string input;
        while (true) {
            std::cout << " ? " << std::flush;
            if (!std::getline(std::cin, input)) return std::nullopt;
            std::istringstream stream(input);
            Integer value;
            if ((stream >> value) && (stream >> std::ws).eof()) {
                scopes_.back()[statement.variable] = value;
                break;
            }
            std::cout << "INVALID NUMBER\n";
        }
    } else if (command == "INDENT") {
        scopes_.emplace_back();
    } else if (command == "DEDENT") {
        if (scopes_.size() == 1) throw std::runtime_error("SCOPE UNDERFLOW");
        scopes_.pop_back();
    } else if (command == "GOTO") {
        return statement.target;
    } else if (command == "IF") {
        const auto a = statement.first->evaluate(scopes_);
        const auto b = statement.second->evaluate(scopes_);
        if ((statement.comparison == '=' && a == b) ||
            (statement.comparison == '<' && a < b) ||
            (statement.comparison == '>' && a > b)) return statement.target;
    }
    return std::nullopt;
}

void Runtime::run() {
    auto current = program_.begin();
    while (current != program_.end()) {
        if (current->second.command == "END") break;
        const auto target = execute(current->second);
        if (target) {
            current = program_.find(*target);
            if (current == program_.end()) throw std::runtime_error("LINE NUMBER ERROR");
        } else {
            ++current;
        }
    }
}

bool Runtime::process(ParsedLine line) {
    if (line.number) {
        if (line.statement) program_.insert_or_assign(*line.number, std::move(*line.statement));
        else program_.erase(*line.number);
        return true;
    }
    if (!line.statement) return true;
    const auto& statement = *line.statement;
    if (statement.command == "QUIT") return false;
    if (statement.command == "RUN") run();
    else if (statement.command == "CLEAR") {
        program_.clear();
        scopes_.clear();
        scopes_.emplace_back();
    } else if (statement.command == "LIST") {
        for (const auto& entry : program_) std::cout << entry.second.source << '\n';
    } else if (statement.command == "HELP") {
        std::cout <<
            "\u652f\u6301\u7684\u547d\u4ee4:\n"
            "  RUN - \u5f00\u59cb\u6267\u884c\u7a0b\u5e8f\n"
            "  LIST - \u5217\u51fa\u5f53\u524d\u6240\u6709\u7684\u7a0b\u5e8f\u884c\n"
            "  CLEAR - \u6e05\u9664\u5f53\u524d\u6240\u6709\u7684\u7a0b\u5e8f\u884c\n"
            "  QUIT - \u9000\u51fa\u89e3\u91ca\u5668\n"
            "  HELP - \u6253\u5370\u5e2e\u52a9\u4fe1\u606f\n\n"
            "\u7a0b\u5e8f\u6307\u4ee4:\n"
            "  [\u884c\u53f7] REM <\u6ce8\u91ca> - \u6ce8\u91ca\u884c\n"
            "  [\u884c\u53f7] LET <\u53d8\u91cf> = <\u8868\u8fbe\u5f0f> - \u8d4b\u503c\u8bed\u53e5\n"
            "  [\u884c\u53f7] PRINT <\u8868\u8fbe\u5f0f> - \u6253\u5370\u8868\u8fbe\u5f0f\u503c\n"
            "  [\u884c\u53f7] INPUT <\u53d8\u91cf> - \u8f93\u5165\u53d8\u91cf\u503c\n"
            "  [\u884c\u53f7] END - \u7ed3\u675f\u7a0b\u5e8f\n"
            "  [\u884c\u53f7] GOTO <\u884c\u53f7> - \u8df3\u8f6c\u5230\u6307\u5b9a\u884c\n"
            "  [\u884c\u53f7] IF <\u8868\u8fbe\u5f0f1> <\u64cd\u4f5c\u7b26> <\u8868\u8fbe\u5f0f2> THEN <\u884c\u53f7> - \u6761\u4ef6\u8df3\u8f6c\n"
            "  [\u884c\u53f7] INDENT - \u8fdb\u5165\u65b0\u7684\u4f5c\u7528\u57df\u5757\n"
            "  [\u884c\u53f7] DEDENT - \u9000\u51fa\u5f53\u524d\u4f5c\u7528\u57df\u5757\n\n"
            "\u7acb\u5373\u6267\u884c\u6307\u4ee4 (\u4e0d\u5e26\u884c\u53f7):\n"
            "  LET <\u53d8\u91cf> = <\u8868\u8fbe\u5f0f>\n"
            "  PRINT <\u8868\u8fbe\u5f0f>\n"
            "  INPUT <\u53d8\u91cf>\n"
            "  INDENT\n  DEDENT\n";
    } else {
        execute(statement);
    }
    return true;
}
}  // namespace basic
