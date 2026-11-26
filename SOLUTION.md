# Scoped BASIC interpreter

Build with `cmake -S . -B build && cmake --build build`, then run
`./build/code`. The judge's in-source CMake build produces `./code`.

The parser tokenizes each line and builds owned expression trees using precedence
climbing. Statements are validated before replacing stored program lines.
An ordered map implements line editing, sorted listing, and jumps. RUN preserves
variables; CLEAR resets both the program and all scopes. Each scope owns a hash
table: assignment writes to the current scope, while lookup searches outward.
Runtime errors terminate the active RUN and return control to the input loop.

Parsing takes linear time in source length. Execution visits each expression
node once, with variable lookup proportional to scope depth on average. Program
line insertion, deletion, and jumps take O(log N) time for N stored lines.
Memory is linear in stored source, expression nodes, and live variable bindings.
Expression ownership uses `std::unique_ptr`; containers own all other state.

Validation against the public course repository:

```sh
python3 tests/check.py build/code /path/to/BasicInterpreter-2025
```

The course repository supplies 100 standard traces and 16 scoped cases. The
standard traces are compared byte-for-byte against its reference executable;
scoped cases use their supplied outputs (ignoring final newlines).
