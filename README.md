# SysY Recursive-Descent Parser

> A hand-written recursive-descent parser for a subset of the **SysY** language (a C-like teaching language). It scans a source program into tokens, builds a full parse tree, and reports syntax errors with line/column information — using **panic-mode recovery** so one run can surface multiple diagnostics. Single-file **C++17**, no external dependencies.

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Build](https://img.shields.io/badge/build-make-427819)
![License](https://img.shields.io/badge/license-MIT-green)

This is the syntax-analysis companion to my [Mini-C-Compiler-Lexer](https://github.com/bakbergen777/Mini-C-Compiler-Lexer): the lexer project stops at tokens, this one takes the token stream the rest of the way to a parse tree.

---

## What It Does

Given a SysY source program, the tool runs three phases and prints each one:

1. **Echoes the source** so the output is self-contained
2. **Lexical analysis** — a scanner turns characters into a token stream (identifiers, keywords, integer/float literals incl. hex and scientific notation, operators, punctuation), tracking the line and column of every token
3. **Syntax analysis** — a recursive-descent parser implements the grammar directly, one function per non-terminal, and emits an ASCII parse tree

It recognises the three statement forms the language subset targets:

```c
x = a + b * 2 ;                  // assignment
if (x > 0) y = 1 ;              // if
if (a == b) c = 1 ; else c = 2 ; // if-else
```

…plus `{ }` blocks, a full expression grammar with correct **precedence and associativity** (`||` < `&&` < equality < relational < `+ -` < `* / %` < unary), parenthesised sub-expressions, and the classic **dangling-else** rule (each `else` binds to the nearest unmatched `if`).

---

## Grammar (EBNF)

The parser is a direct transcription of this grammar — each rule maps to one `parseX()` method, which is what makes recursive descent so readable:

```ebnf
Program     -> { Stmt } EOF
Stmt        -> AssignStmt | IfStmt | Block
Block       -> '{' { Stmt } '}'
AssignStmt  -> LVal '=' Exp ';'
IfStmt      -> 'if' '(' Cond ')' Stmt [ 'else' Stmt ]
LVal        -> IDENT
Cond        -> LOrExp
LOrExp      -> LAndExp { '||' LAndExp }
LAndExp     -> EqExp   { '&&' EqExp }
EqExp       -> RelExp  { ('==' | '!=') RelExp }
RelExp      -> AddExp  { ('<' | '>' | '<=' | '>=') AddExp }
Exp         -> AddExp
AddExp      -> MulExp  { ('+' | '-') MulExp }
MulExp      -> UnaryExp { ('*' | '/' | '%') UnaryExp }
UnaryExp    -> ('+' | '-' | '!') UnaryExp | PrimaryExp
PrimaryExp  -> '(' Exp ')' | LVal | Number
Number      -> INT_CONST | FLOAT_CONST
```

Operator precedence falls straight out of the grammar's layering: the lower a rule sits in the chain, the tighter it binds. Left-recursion is rewritten as `{ ... }` iteration so the descent terminates.

---

## Build & Run

No dependencies beyond a C++17 compiler.

```bash
make                 # builds ./parser
./parser tests/test1.sy      # parse a file
./parser < tests/test1.sy    # …or read from stdin
make test            # run all 3 samples, diff against tests/expected/
make clean
```

**Return codes:** `0` = accepted · `2` = rejected (syntax errors written to stderr). This makes it scriptable in a CI pipeline or a grading harness.

---

## Example

Input (`tests/test1.sy`):

```c
x = 10;
y = x + 5;
if (x > 0)
    y = y * 2;
if (x == y)
    z = 1;
else
    z = 0;
```

Abbreviated output (full token stream + tree in [`tests/expected/out1.txt`](tests/expected/out1.txt)):

```
------------ TOKEN STREAM ------------
  (line 2, col 1)  x
  (line 2, col 3)  =
  (line 2, col 5)  10
  ...
----------- PARSE TREE -----------
Program
|-- Stmt
|   `-- AssignStmt
|       |-- LVal
|       |   `-- IDENT(x)
|       |-- '='
|       |-- Exp
|       |   `-- AddExp
|       |       `-- MulExp
|       |           `-- UnaryExp
|       |               `-- PrimaryExp
|       |                   `-- Number
|       |                       `-- INT_CONST(10)
|       `-- ';'
...
[OK] Parsing finished successfully. No syntax errors.
```

---

## Test Suite

Three programs exercise the parser end-to-end; `make test` diffs live output against the captured `tests/expected/` files.

| Test | Exercises | Result |
|---|---|---|
| `test1.sy` | basic assignment, `if`, `if-else`, expression precedence | accepted, exit `0` |
| `test2.sy` | nested `if-else`, dangling-else binding, `{ }` blocks, `&&` / `\|\|` | accepted, exit `0` |
| `test3.sy` | a deliberate missing semicolon | rejected, **4 diagnostics**, exit `2` |

The error case shows panic-mode recovery in action — one missing `;` is reported, then the parser resynchronises instead of giving up:

```
[Syntax error] line 3, col 1: expected ';' but found 'y'
[Syntax error] line 3, col 3: unexpected token '=' at start of statement
[Syntax error] line 3, col 5: unexpected token '10' at start of statement
[Syntax error] line 3, col 7: unexpected token ';' at start of statement
```

---

## Design Notes

- **Why recursive descent?** For an LL(1)-friendly grammar it is the most direct technique there is: each non-terminal becomes one function, the call stack *is* the parse stack, and the code reads like the grammar. No parser-generator, no opaque tables.
- **Parse tree, not just accept/reject.** Building and printing an explicit `ParseNode` tree makes the structure visible — you can *see* precedence and the dangling-else decision rather than take them on faith.
- **Error handling via panic mode.** On an unexpected token the parser reports it, skips one token, and continues. It is the simplest recovery strategy that still yields more than one diagnostic per run; the trade-off is the cascade of follow-on errors visible in `test3`.
- **Single translation unit.** Lexer, parser, tree printer, and driver live in one file so the whole pipeline is readable top-to-bottom and trivial to build.

---

## Project Layout

```
SysY-Recursive-Descent-Parser/
  src/
    parser.cpp            # lexer + recursive-descent parser + tree printer + driver
  tests/
    test1.sy test2.sy test3.sy
    expected/             # captured stdout (outN) and stderr (errN) for each test
  Makefile                # build + `make test`
  README.md
  LICENSE
```

---

## What I Learned

- **Grammar layering is precedence.** Once the expression rules are stacked `LOr → LAnd → Eq → Rel → Add → Mul → Unary → Primary`, correct precedence and left-associativity are automatic — there is no separate "precedence logic" to get wrong.
- **The dangling-else ambiguity is a parser choice, not a grammar fact.** Greedily attaching `else` to the nearest `if` resolves it in one line, and the parse tree makes that choice explicit.
- **Good diagnostics need positions threaded early.** Carrying `(line, col)` on every token from the lexer is what lets the parser point at the exact character that broke — retrofitting that later would have been painful.

---

## My Role

Sole author — lexer, grammar, recursive-descent parser, parse-tree printer, test suite, and documentation. Built for a Compiler Construction course (Lab 2: Syntax Analysis).
