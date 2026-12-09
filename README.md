# Interpreter

[![CI](https://github.com/whcole21/interpreter/actions/workflows/ci.yml/badge.svg)](https://github.com/whcole21/interpreter/actions/workflows/ci.yml)

An interpreter for a small imperative language, written from scratch in C++17. It's a modular pipeline (**lexer → parser → abstract syntax tree → tree-walking interpreter**), built with test-first habits and milestone pull requests.

The project began as a redesign of a single-file compiler I wrote for a programming languages course. That compiler worked, but it couldn't be maintained: it leaked every node it allocated, relied on global state, took O(n²) time to build its instruction list, and exited on the first error without a message. This repository rebuilds it properly. All code here is my own; none of the course's provided support code is included.

## Status

| Stage | Status |
|---|---|
| Lexer | Done, with unit tests |
| Parser → AST | Done, with unit tests |
| Command-line tool (parse and report, or print tokens) | Done |
| Tree-walking interpreter and variable environment | Next |
| Block scoping, then functions | Planned |

Today the `interpreter` binary checks that a program is syntactically valid and summarizes it, or prints its token stream. Executing programs is the next milestone.

## Quick start

Requires a C++17 compiler (GCC or Clang) and `make`.

```bash
make                 # build ./interpreter
make test            # run the unit tests (Catch2)

./interpreter examples/sum_and_classify.txt
# Parsed successfully: 4 variable(s), 6 top-level statement(s), 1 input value(s)

./interpreter examples/syntax_error.txt
# error: Expected ';' at line 4, found 'output'

./interpreter --tokens examples/syntax_error.txt     # print the token stream
./interpreter < examples/sum_and_classify.txt        # read the program from stdin
```

Exit codes: `0` success, `1` syntax error, `2` usage or file error.

## The language

```
var n, i, total;

{
    input n;
    total = 0;

    for (i = 1; (i <= n); i = i + 1) {
        total = total + i * i;
    }

    if (total > 100) {
        output total;
    } else if (total > 10) {
        output total * 10;
    } else {
        output 0;
    }
}

5
```

A program is a list of variable declarations, a body in braces, and a list of input values that `input` statements consume in order. It supports:

- **Statements:** assignment, `if` / `else if` / `else`, `while`, `for`, `switch` with `case` and `default`, `input`, `output`, and `var` declarations inside blocks
- **Expressions:** integer arithmetic with standard precedence (`*` and `/` before `+` and `-`) and parentheses
- **Comparisons:** `>`, `<`, `>=`, `<=`, `==`, and `<>` (not equal)

<details>
<summary>Full grammar</summary>

```
program     → decl* body inputs
decl        → VAR id_list SEMICOLON
id_list     → ID (COMMA ID)*
body        → LBRACE stmt* RBRACE
stmt        → assign_stmt | while_stmt | if_stmt | switch_stmt | for_stmt
            | output_stmt | input_stmt | var_stmt
assign_stmt → ID EQUAL expr SEMICOLON
var_stmt    → VAR id_list SEMICOLON
if_stmt     → IF condition body (ELSE (if_stmt | body))?
while_stmt  → WHILE condition body
for_stmt    → FOR LPAREN assign_stmt condition SEMICOLON ID EQUAL expr RPAREN body
switch_stmt → SWITCH ID LBRACE case+ (DEFAULT COLON body)? RBRACE
case        → CASE NUM COLON body
output_stmt → OUTPUT expr SEMICOLON
input_stmt  → INPUT ID SEMICOLON
condition   → LPAREN expr relop expr RPAREN
relop       → GREATER | LESS | GEQUAL | LEQUAL | ISEQUAL | NOTEQUAL
expr        → term ((PLUS | MINUS) term)*
term        → factor ((MULT | DIV) factor)*
factor      → LPAREN expr RPAREN | ID | NUM
inputs      → NUM*
```

</details>

## Architecture

```
source text ──► Lexer ──► Parser ──► AST ──► Interpreter (next milestone)
```

| File | Role |
|---|---|
| `src/token.h` | Token types and the `Token` struct (type, text, line number) |
| `src/lexer.h/.cc` | Turns a character stream into tokens, with one token of lookahead |
| `src/ast.h` | Syntax tree node types |
| `src/parser.h/.cc` | Recursive descent parser that builds the AST |
| `src/main.cc` | Command-line entry point |
| `tests/` | Catch2 unit tests for the lexer and the parser |

## Design decisions

- **Ownership through `std::unique_ptr`.** Each AST node has exactly one owner: its parent. `unique_ptr` makes that explicit and frees the whole tree automatically, with no `new` or `delete` anywhere. The original compiler leaked every node.
- **Input is injected, never global.** The lexer reads from any `std::istream&`, whether a file, stdin, or a string in a test. The parser takes a `Lexer&`. No component touches global state, so each can be tested in isolation.
- **Precedence comes from the grammar.** `expr → term → factor` gives `*` and `/` higher precedence than `+` and `-` without a precedence table, and the loops in `parseExpression` and `parseTerm` make operators left-associative.
- **Errors carry line numbers.** Parse errors throw with the line and the token that was found instead of the one expected. The command-line tool reports them and exits with status 1.
- **`else if` without a special node.** `IfStmt::elseBody` is a `unique_ptr<Stmt>`, so it holds either a block (`else`) or another `IfStmt` (`else if`).
- **The lexer never pushes characters back.** It peeks before it consumes. An earlier version used `unget()`, which fails on streams without pushback, such as piped stdin on macOS. A regression test with a custom stream buffer that refuses pushback keeps that bug fixed.

## Testing

```bash
make test
```

Unit tests use [Catch2](https://github.com/catchorg/Catch2), included as a single header in `external/`. They cover every token and statement type, operator precedence, nested blocks and parentheses, error cases (missing semicolons or braces, unexpected tokens, integers out of range), and complete programs. CI builds and runs everything on Ubuntu and macOS for every push and pull request.

## Roadmap

1. **Interpreter and environment:** execute programs by walking the AST, with variables stored in an `Environment`.
2. **End-to-end tests:** example programs paired with their expected output.
3. **Block scoping:** `var` inside a block creates a local variable that shadows outer ones.
4. **Functions:** declarations, calls, parameters, return values, and recursion, using one environment frame per call.

## License

[MIT](LICENSE)