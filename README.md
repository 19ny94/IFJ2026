# IFJ26 compiler

Team project for the IFJ course (Formal Languages and Compilers) at FIT BUT, 2026.

The compiler reads a program in IFJ26 (a subset of Scala) from standard input
and writes the equivalent program in the IFJcode26 intermediate code to
standard output. Errors are reported via the exit code.

## Team

| Name                  | Login      | Work                                                     |
|-----------------------|------------|----------------------------------------------------------|
| Oleksandr Andreichenko| xandreo00  | team lead                                                |
| Daniil Bulgar         | xbulgad00  | recursive descent parser                                 |
| Illia Kuzmichov       | xkuzmii00  | scanner, code generator                                  |
| Yehor Sydorenko       | xsydory00  | symbol table, AST, semantic analysis                     |

## Build

```sh
make            # builds ./ifj26
make clean
```

Requires `gcc` and `make`.

## Usage

```sh
./ifj26 < program.scala > program.ifjcode
```

The generated code can be run with the reference interpreter from `interpret/`
(choose the binary for your platform).

Exit codes:

| Code | Meaning                                        |
|------|------------------------------------------------|
| 0    | OK                                             |
| 1    | lexical error                                  |
| 2    | syntax error                                   |
| 3    | undefined function / variable                  |
| 4    | redefinition                                   |
| 5    | wrong number / type of arguments               |
| 6    | type error                                     |
| 7    | write to an immutable variable                 |
| 10   | other semantic error                           |
| 99   | internal compiler error                        |

## Tests

```sh
make test
```

Runs `run_test.py` with `pytest`. Each test is a `.scala` file in
`tests/expect_N/`, where `N` is the expected exit code of the compiler.

## Code style

```sh
make format           # format sources with clang-format
make format-control   # check formatting only
```

## Project structure

```
src/
  scanner.c            lexical analysis (FSM + indentation, comments)
  parser.c             recursive descent parser
  bottom-up-parse.c    precedence analysis of expressions
  ast.c                abstract syntax tree
  symtable.c           symbol table (AVL trees, scope stack)
  semantic.c           semantic analysis (two passes over AST)
  code-generator.c     IFJcode26 generation
  error.c              error reporting
tests/                 tests grouped by expected exit code
docker/                Dockerfile and submission checker (is_it_ok.sh)
interpret/             IFJcode26 interpreter binaries
docs/                  presentation sources (LaTeX)
dokumentace.pdf        project documentation
```
