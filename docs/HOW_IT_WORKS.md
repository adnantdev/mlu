# How MLU works

MLU is a small **compiler**: it translates a `.mlu` file into C, and the system C compiler turns that into a native program.

```
hello.mlu ──► read + normalize ──► lex ──► parse (tree) ──► generate C ──► cc ──► program
```

The code is split into small files, one per job (see the *Project layout* table in the README). Each step below names the file to read.

## 1. Read and normalize — `src/source.c`
The file is read as raw bytes (UTF-8). `normalize` rewrites old-style chillu sequences into the single modern character, so the keyword always has one canonical spelling.

## 2. Lex — `src/lexer.c`
The lexer cuts the source into **tokens**. `next_token` skips spaces, tabs and `#` comments and returns the next one:

| Token | Example |
|---|---|
| `TOK_PRINT` | `എഴുതുക`, `print` |
| `TOK_NAME` | `പേര്`, `x1` |
| `TOK_NUMBER` | `25`, `-3` |
| `TOK_STRING` | `"hi"` |
| `TOK_EQUALS` | `=` |
| `TOK_NEWLINE`, `TOK_END` | end of a line, end of the file |
| `TOK_OTHER` | any other character |

`വയസ്സ് = 25` becomes `NAME EQUALS NUMBER NEWLINE`. A keyword must stand alone: `print2` is a name. The lexer never prints errors; a bad token (a string with no closing quote) is reported by the parser when it uses it, so errors always appear in source order.

## 3. Parse — `src/parser.c`, `src/ast.h`, `src/variables.c`
The parser is **recursive descent**: one small function per grammar rule (`parse_statement`, `parse_print`, `parse_assign`, `parse_value`). It reads tokens and builds a **syntax tree** of `Node`s (`src/ast.h`):

```mlu
വയസ്സ് = 25
print വയസ്സ്
```
```
NODE_ASSIGN (var 0, first time)
 └─ NODE_NUMBER 25
NODE_PRINT
 └─ NODE_VAR (var 0)
```

The variable table lives in `src/variables.c`: the first assignment declares the variable and fixes its type, and later assignments must match it. Names are looked up while parsing, so the first error in the file is the one reported, as a Malayalam message with the line number.

## 4. Generate C — `src/codegen.c`
`gen_program` walks the tree and writes one C statement per node. For `എഴുതുക "hi"` we emit:

```c
printf("%s\n", "hi");
```

Variables become C variables (`v0`, `v1`, ...):

```mlu
വയസ്സ് = 25
print വയസ്സ്
```
```c
long long v0 = 25LL;
printf("%lld\n", v0);
```

`write_c` wraps all emitted statements in a `main` function. Try it:

```sh
mlu examples/hello.mlu --emit-c
cat examples/hello.c
```

## 5. Compile and run — `src/main.c`
- default: compile to a temporary program, run it, delete it
- `--build` / `-o`: keep the executable

## Add your own keyword (example: `ശബ്ദം` prints in capitals)
1. **Add the keyword bytes** next to `KW_PRINT` in `src/keywords.h` (the UTF-8 bytes of the word; `python3 -c 'print("ശബ്ദം".encode().hex())'` helps).
2. In `next_token` (`src/lexer.c`), return a new token kind for it, next to `TOK_PRINT`.
3. Add a node kind in `src/ast.h`, and in `parse_statement` (`src/parser.c`) build that node when the statement starts with your token.
4. In `gen_program` (`src/codegen.c`), emit different C for the new node (for example call `toupper` in a loop).
5. Add a test in `tests/cases/`, a line in `docs/LANGUAGE.md`, and an entry in `CHANGELOG.md`.

## Where to go next
Math means `parse_value` grows into an *expression* parser: `parse_expression` handles `+ -` and calls `parse_term` for `* /`, which calls `parse_value`, so `*` binds tighter than `+` and the tree comes out right. Conditions and loops add a node that holds a list of statements (a *block*). The syntax tree is already there for both. See the roadmap in the README.