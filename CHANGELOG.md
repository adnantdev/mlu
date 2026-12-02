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