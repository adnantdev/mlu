# How MLU works

MLU is a small **compiler**: it translates a `.mlu` file into C, and the system C compiler turns that into a native program.

```
hello.mlu ──► read + normalize ──► lex + parse ──► generate C ──► cc ──► program
```

Everything lives in [`src/mlu.c`](../src/mlu.c). Follow along with the function names.

## 1. Read and normalize — `read_file`, `normalize`
The file is read as raw bytes (UTF-8). `normalize` rewrites old-style chillu sequences into the single modern character, so the keyword always has one canonical spelling.

## 2. Lex — inside `compile_source`
The lexer looks at one line at a time and splits it into pieces:
- skip spaces and tabs
- stop at `#` (comment)
- read a **word** (the keyword) up to a space or quote
- read a **string** between double quotes, handling `\n`, `\t`, `\"`, `\\`

## 3. Parse — inside `compile_source`
Each line must look like `KEYWORD "string"`. If it doesn't, we print a Malayalam error with the line number and stop. That check *is* the parser; with only one statement the grammar is tiny. Bigger languages build a tree here.

## 4. Generate C — `emit_c_string`, `write_c`
For `എഴുതുക "hi"` we emit:

```c
printf("%s\n", "hi");
```

`write_c` wraps all emitted statements in a `main` function. Try it:

```sh
mlu examples/hello.mlu --emit-c
cat examples/hello.c
```

## 5. Compile and run — `main`
- default: compile to a temporary program, run it, delete it
- `--build` / `-o`: keep the executable

## Add your own keyword (example: `ശബ്ദം` prints in capitals)
1. **Add the keyword bytes** next to `KW_PRINT` in `mlu.c` (the UTF-8 bytes of the word; `python3 -c 'print("ശബ്ദം".encode().hex())'` helps).
2. In `compile_source`, accept it where the code checks `strcmp(w, KW_PRINT)`, and remember which keyword was used.
3. Emit different C for it (for example call `toupper` in a loop).
4. Add a test in `tests/cases/`, a line in `docs/LANGUAGE.md`, and an entry in `CHANGELOG.md`.

## Where to go next
Variables mean the parser must remember names and values; conditions and loops mean it must parse *blocks*. That is when a real syntax tree (AST) becomes worthwhile. See the roadmap in the README.
