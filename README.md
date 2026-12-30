# linear-algebra
Library for linear algebra calculations

## Layout

- `include/`, `src/`, `tests/`: the library
- `app/`: `la_calc`, a small calculator language on top of the library
- `explorations/`: `la_calc` scripts that use both to look into something

Run a script, optionally saving its output (`explorations/output/` is not
tracked by git):

```bash
make
bin/la_calc explorations/petersen.la
mkdir -p explorations/output
bin/la_calc explorations/petersen.la > explorations/output/petersen.txt
```

A script stops at its first error, reports the file and line, and exits with
a nonzero status.

## Dev Tools

These are the tools I use to develop this project:

- Compiler: `clang++` (C++17)
- Language server: `clangd`
- Build system: `make` (see `Makefile`)
- Compilation database: `Bear`
- Formatter (optional): `clang-format`, clang-format-17

For macOS, everything is available in Apple Developer Tools and MacPorts (Bear).

To regenerate `compile_commands.json`:
```bash
bear -- make clean all
```

To run test coverage:
```sh
make coverage        # build + run instrumented tests, print per-file report
make coverage-html   # same, plus a browsable report at coverage/html/index.html
```
