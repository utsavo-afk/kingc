# kingc

Exercises and projects for K. N. King, *C Programming: A Modern Approach*
(2nd ed.), using C99 (`-std=c99`, like the book), LLVM 22 (clang, lld, lldb,
clangd) and a plain Makefile. Same layout and keys as `../ppp3`.

```
src/ch01/hello.c            <- your programs, one folder per chapter/topic
src/examples/               <- dbg() tour, sanitizer demo
include/dbg.h               <- dbg(...) pretty-printer, force-included everywhere
build/debug/src/ch01/hello  <- the built program
```

## Everyday use

| Want to…               | VS Code                | Terminal                             |
|------------------------|------------------------|--------------------------------------|
| build current file     | `F7` or `Ctrl+Shift+B` | `make build FILE=src/ch01/hello.c`   |
| run current file       | `F6`                   | `make run FILE=src/ch01/hello.c`     |
| debug current file     | `F5` (breakpoints)     |                                      |
| new exercise           |                        | `make new CH=02 NAME=drill`          |
| optimized build + run  | `Shift+F6`             | `make MODE=release run FILE=...`     |
| pass program arguments |                        | `make run FILE=... ARGS="a b"`       |
| build everything       |                        | `make -j`                            |

While debugging: `F9` breakpoint, `F10` step over, `F11` step into,
`Shift+F11` step out, `F5` continue, `Shift+F5` stop.

The F-keys live in your **user** keybindings
(`~/.config/Code/User/keybindings.json`) and only apply to files inside
`~/Workspace/kingc`. Click into the editor first: they don't fire while the
terminal has focus.

## Safety nets (debug builds)

* **AddressSanitizer**: out-of-bounds reads/writes, use-after-free, double
  free, memory leaks (reported at exit).
* **UBSan**: signed overflow, bad shifts, misaligned/NULL pointer use, array
  index out of bounds.
* **Warnings**: on top of `-Wall -Wextra -Wpedantic`, there's `-Wconversion`
  (silent `double`→`int` and narrowing), `-Wshadow`, `-Wvla`,
  `-Wstrict-prototypes` (write `int f(void)`, not `int f()`), `-Wformat=2`.
* **`-std=c99 -Wpedantic`**: code from later standards (C11 `_Static_assert`,
  C23 `nullptr`, `auto`, `bool` without `<stdbool.h>`, ...) is rejected or
  warned about, so you stay within what the book teaches. To try a newer
  standard, change `-std=c99` in the Makefile's `CFLAGS`.

`make run FILE=src/examples/asan_demo.c ARGS=1` (try 1–4) shows what each
report looks like.

## dbg()

It's always available, with no include needed. It prints to stderr, with the
expression, its value and its type, and returns the value:

```c
dbg(x);                  // [src/ch01/a.c:7 (main)] x = 42  int
int y = dbg(f(x)) + 1;   // wraps any expression
dbg();                   // just file:line (function)
dbg(arr);                // arr = [3, 1, 4]  int[3]  (real arrays only)
dbg_arr(p, n);           // p[0..n] = [0, 0.5, 1]  double[3]
dbg_struct(pt);          // every field of a struct (nested too)
```

It handles all integer/float types, `bool`, `char` (`'A' 65`), strings, typed
pointers (`0x7b.. -> 42`; NULL and dangling pointers are flagged instead of
crashing), arrays of those, and structs via `dbg_struct`. enums print as
numbers. It works under `-std=c99` (it uses a few clang extensions
internally, marked so they don't trigger `-Wpedantic` in your code). One
side effect: since it's force-included, `<stdio.h>`, `<stdlib.h>` and
`<string.h>` are always visible, so a missing `#include` of those won't be
an error here. Release builds (`MODE=release`) turn it into a no-op. Run
`make run FILE=src/examples/dbg_demo.c` for the tour.

## Editor

* **clangd 22**: completion, hover docs, go-to-definition, inlay hints and
  clang-tidy hints. It reads
  `compile_flags.txt`, which `make` writes (it also runs when the folder
  opens), so the editor sees exactly the compiler's flags. Your global
  `~/.config/clangd/config.yaml` skips this folder (it forces C++ elsewhere).
* **Format on save**: Google style (`.clang-format`), with `int *p` pointer
  placement, which is the usual C style.
* **clang-tidy** (`.clang-tidy`): kept to checks that find real bugs:
  bugprone-*, the static analyzer (finds leaks and NULL dereferences without
  running), and classic C naming (`snake_case` everything, `UPPER_CASE`
  macros and enum constants). Noisy checks are switched off; the file lists
  which ones and why. `include/` isn't linted.
* **Semantic colors**: the same Monokai palette as ppp3.
