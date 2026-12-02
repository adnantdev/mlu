# How MLU works

MLU is a small **compiler**: it translates a `.mlu` file into C, and the system C compiler turns that into a native program.

```
hello.mlu ──► read + normalize ──► lex + parse ──► generate C ──► cc ──► program
```

The code is split into small files, one per job (see the *Project layout* table in the README). Each step below names the file to read.

## 1. Read and normalize — `src/source.c`
The file is read as raw bytes (UTF-8). `normalize` rewrites old-style chillu sequences into the single modern character, so the keyword always has one canonical spelling.

## 2. Lex — `src/compiler.c`
The lexer looks at one line at a time and splits it into pieces:
- skip spaces and tabs
- stop at `#` (comment)
- read a **word** (the keyword or a variable name) up to a space, a quote or `=`
- read a **value** with `parse_value`: a string (handling `\n`, `\t`, `\"`, `\\`), a number, or a variable name

## 3. Parse — `src/compiler.c`, `src/variables.c`
Each line must look like `print VALUE` or `NAME = VALUE`. `compile_source` decides which one it is, and `parse_value` reads the value and tells us whether it is a number or text. The variable table lives in `src/variables.c`: the first assignment declares the variable and fixes its type, and later assignments must match it. Any other shape is a Malayalam error with the line number. Bigger languages build a tree here.

## 4. Generate C — `src/codegen.c`
For `എഴുതുക "hi"` we emit:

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
2. In `compile_source` (`src/compiler.c`), accept it where the code checks `strcmp(word, KW_PRINT)`, and remember which keyword was used.
3. Emit different C for it (for example call `toupper` in a loop).
4. Add a test in `tests/cases/`, a line in `docs/LANGUAGE.md`, and an entry in `CHANGELOG.md`.

## Where to go next
Math means `parse_value` has to grow into an *expression* parser (`*` binds tighter than `+`); conditions and loops mean it must parse *blocks*. That is when a real syntax tree (AST) becomes worthwhile. See the roadmap in the README.