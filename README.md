# MLU — a programming language in Malayalam

**MLU** (മലയാളം) is a small, open-source programming language whose keywords are written in Malayalam. The compiler is written in plain C and split into small files, so you can use it **and** learn how a language is built.

```mlu
# hello.mlu
പേര് = "Arun"
വയസ്സ് = 25
എഴുതുക "നമസ്കാരം!"
എഴുതുക പേര്
print വയസ്സ്
```

```
$ mlu hello.mlu
നമസ്കാരം!
Arun
25
```

> Status: **v0.2** — a very small language on purpose. It is a starting point to learn from and grow together. See the [roadmap](#roadmap).

## Install

You need a C compiler (`cc`, `gcc` or `clang`).

**Linux / macOS**
```sh
git clone https://github.com/adnantdev/mlu.git
cd mlu
make
sudo make install        # or: make install PREFIX=$HOME/.local
```

**Windows**: a v0.2.0 release is available on [GitHub](https://github.com/adnantdev/mlu/releases/tag/v0.2.0). To build from source, install [MSYS2](https://www.msys2.org/), open the *UCRT64* shell and run:
```sh
pacman -S mingw-w64-ucrt-x86_64-gcc make
make
```
`mlu` compiles your program with `gcc`, so make sure `gcc` is on your PATH.

No `make`? Compile all the files in `src`:
```sh
cc src/*.c -o mlu
```
On Windows PowerShell, list them instead: `gcc src/main.c src/buffer.c src/source.c src/lexer.c src/parser.c src/ast.c src/variables.c src/codegen.c src/compiler.c -o mlu`

## Usage

```sh
mlu hello.mlu            # compile and run (like python hello.py)
mlu hello.mlu --build    # make a standalone executable ./hello
mlu hello.mlu -o app     # make an executable named app
mlu hello.mlu --emit-c   # only write hello.c, to see the generated C
mlu --version
```

## The language (v0.2)

| Syntax | Meaning | Example |
|---|---|---|
| `എഴുതുക` | print a value, then a new line | `എഴുതുക "hello"` |
| `print` | same as `എഴുതുക` (English alias) | `print "hello"` |
| `name = value` | create or change a variable | `വയസ്സ് = 25` |
| `+ - * /` `( )` | math on whole numbers | `എഴുതുക (2 + 3) * 4` |
| `#` | comment until end of line | `# note` |

- A **value** is a `"text"`, a whole number (`25`, `-3`), another variable, or math on numbers (`വില * 4`).
- `/` keeps the whole part: `7 / 2` is `3`. Dividing by zero, or an answer too big for 64 bits, is an error.
- A variable's type (text or number) is fixed by its first assignment.
- Variable names can use Malayalam or English letters, digits and `_`.
- Strings support `\n`, `\t`, `\"` and `\\`.
- Files must be UTF-8 and end in `.mlu`.

Full details: [docs/LANGUAGE.md](docs/LANGUAGE.md). More programs: [`examples/`](examples).

## Project layout

Looking for a feature? Start here:

| File | What it does |
|---|---|
| `src/main.c` | command line options, runs the steps |
| `src/source.c` | reads the `.mlu` file, fixes Malayalam spelling |
| `src/lexer.c` | cuts the source into tokens (words, numbers, strings) |
| `src/parser.c` | checks the grammar and builds the syntax tree (math included) |
| `src/ast.h` | the syntax tree: one node kind per kind of statement or value |
| `src/compiler.c` | joins the steps: parse, then generate C |
| `src/variables.c` | the table of variable names and types |
| `src/codegen.c` | walks the syntax tree and writes the C code, with checked math |
| `src/buffer.c` | the growable text buffer |
| `src/keywords.h` | the keyword words (`എഴുതുക`, `print`) |
| `tests/` | run-and-compare tests (`make test`) |
| `examples/` | sample `.mlu` programs |

## Learn how it works

MLU is a real compiler in miniature: **source → lexer → parser → syntax tree → C code → native program**.
[docs/HOW_IT_WORKS.md](docs/HOW_IT_WORKS.md) walks through the code step by step and shows how to add your own keyword.

## Roadmap

- [x] v0.1 — print, comments, string escapes
- [x] v0.2 — variables and numbers
- [ ] v0.3 — math (`+ - * /`)
- [ ] v0.4 — `if` / `else`, loops
- [ ] v0.5 — functions, user input
- [ ] Later — lists, files, better error recovery, an editor syntax-highlighting file

Ideas and keyword suggestions in Malayalam are very welcome — open an issue!

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md). Small changes (a test, a doc fix, a new example) are as welcome as new features.

## License

[MIT](LICENSE)