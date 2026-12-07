# Mini Compiler (Flex + Bison)

Compiler front-end for a small C-like language: lexer, parser, AST,
symbol table, semantic analysis and three address code (TAC) generation.
Compiler Construction Lab project, Metropolitan University Bangladesh.

Author: AFRINA AKTER MIM, 232-115-286

## Features
- Types: int, float, bool
- Arithmetic, relational and logical operators, unary `-` and `!`
- Statements: declaration (with optional initializer), assignment, print,
  if / else / else-if, while, for, nested blocks with scoping
- Lexical, syntax and semantic error reporting with line numbers
- Syntax error recovery (`error ';'` rule)
- Bonus: Graphviz AST output, constant folding, for loop

## Requirements
Ubuntu/Debian: `sudo apt install build-essential flex bison graphviz`

## Build
    make

## Run
    ./mcc examples/sample.mc              print TAC
    ./mcc -a -s examples/sample.mc        also print AST and symbol table
    ./mcc -O examples/sample.mc           with constant folding
    ./mcc -d ast.dot examples/sample.mc   write the AST for Graphviz
    dot -Tpng ast.dot -o ast.png
    ./mcc -o out.tac examples/sample.mc   write TAC to a file

## Test
    make test

## Layout
    src/lexer         Flex specification
    src/parser        Bison grammar
    src/ast           AST nodes, printer, Graphviz writer
    src/symbol_table  scoped symbol table
    src/semantic      type and scope checking
    src/codegen       TAC generator
    src/optimizer     constant folding
    tests/            valid and invalid programs with expected output
    examples/         sample programs
    docs/             report, screenshots
