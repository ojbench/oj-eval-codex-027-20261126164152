#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace basic {
using Integer = std::int32_t;
using Scope = std::unordered_map<std::string, Integer>;
using Scopes = std::vector<Scope>;

struct Expression {
    enum class Kind { Constant, Variable, Binary } kind;
    Integer value = 0;
    std::string name;
    char op = 0;
    std::unique_ptr<Expression> left, right;
    Integer evaluate(const Scopes& scopes) const;
};

struct Statement {
    std::string command, variable, source;
    std::unique_ptr<Expression> first, second;
    char comparison = 0;
    int target = 0;
};

struct ParsedLine {
    std::optional<int> number;
    std::optional<Statement> statement;
};

ParsedLine parse(const std::string& source);

class Runtime {
public:
    bool process(ParsedLine line);
private:
    std::map<int, Statement> program_;
    Scopes scopes_{1};
    // A returned line number is a jump; END is handled by the run loop.
    std::optional<int> execute(const Statement& statement);
    void run();
};
}  // namespace basic
