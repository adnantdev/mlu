# MLU — a programming language in Malayalam

**MLU** (മലയാളം) is a small, open-source programming language whose keywords are written in Malayalam. The compiler is written in plain C, in a single readable file, so you can use it **and** learn how a language is built.

```mlu
# hello.mlu
എഴുതുക "hello world"
എഴുതുക "നമസ്കാരം!"
```

```
$ mlu hello.mlu
hello world
നമസ്കാരം!
```

> Status: **v0.1** — a very small language on purpose. It is a starting point to learn from and grow together. See the [roadmap](#roadmap).

## Install

You need a C compiler (`cc`, `gcc` or `clang`).

**Linux / macOS**
```sh
git clone https://github.com/<your-username>/mlu.git
cd mlu
make
sudo make install        # or: make install PREFIX=$HOME/.local
```

**Windows**: install [MSYS2/MinGW](https://www.msys2.org/) (for `gcc`), then run `make` in the MSYS2 shell.

No `make`? Just run `cc src/mlu.c -o mlu`.

## Usage

```sh
mlu hello.mlu            # compile and run (like python hello.py)
mlu hello.mlu --build    # make a standalone executable ./hello
mlu hello.mlu -o app     # make an executable named app
mlu hello.mlu --emit-c   # only write hello.c, to see the generated C
mlu --version
```

## The language (v0.1)

| Keyword | Meaning | Example |
|---|---|---|
| `എഴുതുക` | print text, then a new line | `എഴുതുക "hello"` |
| `#` | comment until end of line | `# note` |

Strings are in double quotes and support `\n`, `\t`, `\"` and `\\`.
Files must be UTF-8 and end in `.mlu`.

Full details: [docs/LANGUAGE.md](docs/LANGUAGE.md). More programs: [`examples/`](examples).

## Learn how it works

MLU is a real compiler in miniature: **source → lexer → parser → C code → native program**.
[docs/HOW_IT_WORKS.md](docs/HOW_IT_WORKS.md) walks through `src/mlu.c` step by step and shows how to add your own keyword.

## Roadmap

- [ ] v0.2 — variables and numbers, math
- [ ] v0.3 — `if` / `else`, loops
- [ ] v0.4 — functions, user input
- [ ] Later — lists, files, a proper error recovery, an editor syntax-highlighting file

Ideas and keyword suggestions in Malayalam are very welcome — open an issue!

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md). Small changes (a test, a doc fix, a new example) are as welcome as new features.

## License

[MIT](LICENSE)
