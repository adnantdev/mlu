# Contributing to MLU

Thank you for helping! MLU is a learning project, so clear and simple code matters more than clever code.

## Setup
```sh
git clone https://github.com/<your-username>/mlu.git
cd mlu
make          # builds ./mlu
make test     # runs all tests
```

## Ways to help
- Add an example program in `examples/`
- Add a test in `tests/cases/` (a `.mlu` file + a `.expected` file with the exact output) or `tests/errors/` (a program that must fail)
- Improve the docs or fix a typo (English or Malayalam)
- Suggest or implement a feature from the roadmap — open an issue first so we can agree on the Malayalam keyword

## Guidelines
- Keep the compiler in plain C99 with no external libraries.
- Keep it warning-free with `-Wall -Wextra`.
- Every new feature needs at least one test and a line in `docs/LANGUAGE.md` and `CHANGELOG.md`.
- Error messages are in Malayalam and must include the line number.
- Source files are UTF-8.

## Pull requests
1. Fork and create a branch.
2. Make your change, run `make test`.
3. Open a pull request describing what and why.
