# Changelog

## 0.1.0
- First release: compiler written in C
- `എഴുതുക "text"` prints text to the terminal
- `#` comments, string escapes (`\n`, `\t`, `\"`, `\\`)
- `mlu file.mlu` compiles and runs; `--build`, `-o`, `--emit-c`, `--version`, `--help`
- Malayalam error messages with line numbers
- Handles both chillu encodings of the keyword

## 0.2.0
- Variables: `name = "text"` or `name = 25`; print accepts variables and numbers
- Source split into modules (main, source, compiler, variables, codegen, buffer, keywords)

## Unreleased
- Numbers outside the 64-bit range are now a Malayalam error with the line number (they used to print a wrong value)
- Numbers with leading zeros are decimal: `010` prints 10 (it printed 8, and `09` failed to compile)
- Tests for variables, number limits and variable errors
- Compiler rewritten as lexer (`src/lexer.c`) → parser (`src/parser.c`) → syntax tree (`src/ast.h`) → code generator, so math, `if` and loops can be added; programs, output and error messages are unchanged
