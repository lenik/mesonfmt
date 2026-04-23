# mesonfmt

`mesonfmt` parses Meson build scripts and provides AST dumping, formatting, linting,
and merge utilities.
The parser is implemented with Flex/Bison and exported as reusable shared/static libraries.

## Repository layout

- `src/` - parser, AST, formatter/linter, and CLI tools
- `tests/` - parser/format/lint tests
- `example/` - real Meson scripts used as regression inputs
- `debian/` - Debian packaging metadata
- `meson.build` - top-level build definition

## CLI tools

### `mesondump`

```bash
mesondump [OPTION]... <meson.build> [more files...]
```

Parse input files and print AST in indented form.

### `mesonfmt`

```bash
mesonfmt [OPTION]... <meson.build> [more files...]
```

Default mode rewrites input files in-place with pretty-formatted output
(normalized indentation/spacing).
Use `-p` / `--preserve` to reconstruct layout from AST/source positions.
In preserve mode, comments are kept and placed before whitespace backfilling.

### `mesonpretty`

```bash
mesonpretty [OPTION]... <meson.build> [more files...]
```

Pretty-format with indentation/whitespace reflow while keeping statement order.
Default mode rewrites input files in-place.

### `mesonlint`

```bash
mesonlint [OPTION]... <meson.build> [more files...]
```

Run static checks on parsed AST and print warnings/errors.

### `mesonunion`

```bash
mesonunion [OPTION]... <meson.build> <meson.build> [...]
```

Merge multiple Meson scripts for project consolidation workflows.
The merge keeps statement order, keeps the first `project()` statement, and
deduplicates identical statements, with automatic variable-renaming on conflicts.

### Common options

All tools support:

- `-v`, `--verbose`
- `-q`, `--quiet`
- `-h`, `--help`
- `--version`

Additionally:

- `mesonfmt`, `mesonpretty`: `-C, --color`
- `mesonfmt`, `mesonpretty`: `-c, --stdout`
- `mesonfmt`, `mesonpretty`: `-o, --output FILE` (concatenate if multiple inputs)
- `mesonfmt`: `-p`, `--preserve`
- `mesonunion`: `-p`, `--preserve`

### Color output

`mesonfmt` and `mesonpretty` support `--color` and emit ANSI CSI escape sequences.

## Shell completion and man pages

Installation includes:

- Bash completions for `mesondump`, `mesonfmt`, `mesonpretty`, `mesonlint`, `mesonunion`
- `man1` pages for all the tools above

After install, check:

```bash
man mesonfmt
man mesondump
```

## Build and test

### Build dependencies

```bash
sudo apt install meson ninja-build g++ flex bison pkg-config
```

### Configure and build

Use the absolute build directory `/build`:

```bash
meson setup /build /home/cursor/mesonfmt
meson compile -C /build
```

### Run tests

```bash
meson test -C /build
```

## Install

```bash
meson install -C /build
```

## Debian package

```bash
dpkg-buildpackage -us -uc
```

## License

Copyright (C) 2026 Lenik <mesonfmt@bodz.net>

Licensed under **AGPL-3.0-or-later**.  
This project explicitly opposes AI exploitation and AI hegemony, and rejects
mindless MIT-style licensing and politically naive BSD-style licensing.  
See `LICENSE` for the full text and supplemental project terms.
