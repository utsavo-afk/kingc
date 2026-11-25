// dbg.h - a Rust-style dbg() for C99 and later (clang).
//
//   dbg(x);                  // [src/ch01/main.c:7 (main)] x = 42  int
//   int y = dbg(f(x)) + 1;   // dbg(expr) returns expr, so it can wrap anything
//   dbg();                   // just prints "file:line (function)"
//   dbg(arr);                // real arrays print their elements: [1, 2, 3]
//   dbg_arr(p, n);           // n elements behind a pointer (e.g. malloc'd)
//   dbg_struct(pt);          // every field of a struct, nested ones too
//
// It prints (to stderr, colored when stderr is a terminal):
//   every integer/float type, _Bool, char ('A' 65), strings (char*), typed
//   pointers (address -> pointee, NULL and dangling pointers flagged instead
//   of crashing), fixed-size arrays of any of those, and structs/unions.
//
// Notes:
//   * The Makefile force-includes this into every program, so you never need
//     to #include it yourself.
//   * enums print as their integer value (C has no way to get the name).
//   * A struct passed to plain dbg() prints its size and a hint to use
//     dbg_struct() (C's _Generic can't tell structs apart from each other).
//   * Define DBG_DISABLE (release builds do) to make dbg(...) a pass-through.
//   * Uses clang/GNU extensions (statement expressions, __auto_type,
//     __typeof__, __builtin_dump_struct) and C11's _Generic, so it works in
//     -std=c99 too. It's marked as a system header, so -Wpedantic doesn't
//     complain about those in your code.

#ifndef C_DBG_H
#define C_DBG_H

#ifdef __cplusplus
#error "dbg.h is the C version; this folder is for C programs"
#endif

// Treat this file like a system header: no -Wpedantic warnings for the
// extensions above, either here or where dbg() is expanded in your code.
#pragma clang system_header

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>  // struct iovec
#include <unistd.h>   // isatty, getpid

// glibc only declares this with _GNU_SOURCE, which we don't want to force on
// every program (it would quietly allow non-standard functions). Used to
// check that a pointer is readable before following it.
extern ssize_t process_vm_readv(pid_t, const struct iovec*, unsigned long,
                                const struct iovec*, unsigned long,
                                unsigned long);

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wgnu-statement-expression"
#pragma clang diagnostic ignored "-Wgnu-zero-variadic-macro-arguments"
#pragma clang diagnostic ignored "-Wformat-nonliteral"
#pragma clang diagnostic ignored "-Wunused-function"

enum { DBG__MAX_ELEMS = 100 };  // elements shown per array

// --------------------------------------------------------------- kinds --
typedef enum {
  DBG__UNKNOWN,
  DBG__BOOL,
  DBG__CHAR,
  DBG__SCHAR,
  DBG__UCHAR,
  DBG__SHORT,
  DBG__USHORT,
  DBG__INT,
  DBG__UINT,
  DBG__LONG,
  DBG__ULONG,
  DBG__LLONG,
  DBG__ULLONG,
  DBG__FLOAT,
  DBG__DOUBLE,
  DBG__LDOUBLE,
  DBG__STR,   // char* / const char*
  DBG__VOIDP  // void* (address only)
} dbg__kind;

static const char* const dbg__type_names[] = {
    "?",          "bool",          "char",      "signed char",
    "unsigned char", "short",      "unsigned short", "int",
    "unsigned",   "long",          "unsigned long", "long long",
    "unsigned long long", "float", "double",    "long double",
    "char*",      "void*",
};

static const size_t dbg__sizes[] = {
    0,
    sizeof(_Bool),
    sizeof(char),
    sizeof(signed char),
    sizeof(unsigned char),
    sizeof(short),
    sizeof(unsigned short),
    sizeof(int),
    sizeof(unsigned),
    sizeof(long),
    sizeof(unsigned long),
    sizeof(long long),
    sizeof(unsigned long long),
    sizeof(float),
    sizeof(double),
    sizeof(long double),
    sizeof(char*),
    sizeof(void*),
};

// The kind of a value of scalar type T.
#define DBG__KIND(v)                       \
  _Generic((v),                            \
      _Bool: DBG__BOOL,                     \
      char: DBG__CHAR,                     \
      signed char: DBG__SCHAR,             \
      unsigned char: DBG__UCHAR,           \
      short: DBG__SHORT,                   \
      unsigned short: DBG__USHORT,         \
      int: DBG__INT,                       \
      unsigned: DBG__UINT,                 \
      long: DBG__LONG,                     \
      unsigned long: DBG__ULONG,           \
      long long: DBG__LLONG,               \
      unsigned long long: DBG__ULLONG,     \
      float: DBG__FLOAT,                   \
      double: DBG__DOUBLE,                 \
      long double: DBG__LDOUBLE,           \
      char*: DBG__STR,                     \
      const char*: DBG__STR,               \
      void*: DBG__VOIDP,                   \
      const void*: DBG__VOIDP,             \
      default: DBG__UNKNOWN)

// The kind of what a pointer p points to (DBG__UNKNOWN if not a known type).
#define DBG__PKIND(p)                                     \
  _Generic((p),                                           \
      _Bool*: DBG__BOOL, const _Bool*: DBG__BOOL,           \
      signed char*: DBG__SCHAR, const signed char*: DBG__SCHAR, \
      unsigned char*: DBG__UCHAR, const unsigned char*: DBG__UCHAR, \
      short*: DBG__SHORT, const short*: DBG__SHORT,       \
      unsigned short*: DBG__USHORT, const unsigned short*: DBG__USHORT, \
      int*: DBG__INT, const int*: DBG__INT,               \
      unsigned*: DBG__UINT, const unsigned*: DBG__UINT,   \
      long*: DBG__LONG, const long*: DBG__LONG,           \
      unsigned long*: DBG__ULONG, const unsigned long*: DBG__ULONG, \
      long long*: DBG__LLONG, const long long*: DBG__LLONG, \
      unsigned long long*: DBG__ULLONG, const unsigned long long*: DBG__ULLONG, \
      float*: DBG__FLOAT, const float*: DBG__FLOAT,       \
      double*: DBG__DOUBLE, const double*: DBG__DOUBLE,   \
      long double*: DBG__LDOUBLE, const long double*: DBG__LDOUBLE, \
      char**: DBG__STR, const char**: DBG__STR,           \
      char* const*: DBG__STR, const char* const*: DBG__STR, \
      char*: DBG__CHAR, const char*: DBG__CHAR,           \
      default: DBG__UNKNOWN)

// ------------------------------------------------------------- colors --
static inline _Bool dbg__color(void) {
  static int on = -1;
  if (on < 0) on = isatty(2) && getenv("NO_COLOR") == NULL;
  return on;
}
static inline const char* dbg__ansi(const char* code) {
  return dbg__color() ? code : "";
}
#define DBG__DIM dbg__ansi("\033[2m")
#define DBG__BOLD dbg__ansi("\033[1;36m")
#define DBG__GREEN dbg__ansi("\033[32m")
#define DBG__RESET dbg__ansi("\033[0m")

// ------------------------------------------------------------ helpers --
static inline _Bool dbg__readable(const void* p, size_t n) {
  if (p == NULL) return 0;
  char buf[64];
  struct iovec local = {buf, n < sizeof buf ? n : sizeof buf};
  struct iovec remote = {(void*)p, local.iov_len};
  return process_vm_readv(getpid(), &local, 1, &remote, 1, 0) ==
         (ssize_t)local.iov_len;
}

static inline void dbg__quote(const char* s, size_t n, char q) {
  fputc(q, stderr);
  for (size_t i = 0; i < n; ++i) {
    unsigned char c = (unsigned char)s[i];
    switch (c) {
      case '\n': fputs("\\n", stderr); break;
      case '\t': fputs("\\t", stderr); break;
      case '\r': fputs("\\r", stderr); break;
      case '\0': fputs("\\0", stderr); break;
      case '\\': fputs("\\\\", stderr); break;
      default:
        if (c == (unsigned char)q)
          fprintf(stderr, "\\%c", c);
        else if (c < 0x20 || c == 0x7f)
          fprintf(stderr, "\\x%02x", c);
        else
          fputc(c, stderr);
    }
  }
  fputc(q, stderr);
}

static inline void dbg__str(const char* s) {
  if (s == NULL) {
    fputs("NULL", stderr);
    return;
  }
  // Check the string is readable a chunk at a time, then print it.
  size_t n = 0;
  for (;;) {
    if (!dbg__readable(s + n, 1)) {
      fprintf(stderr, "%p (unreadable!)", (const void*)s);
      return;
    }
    if (s[n] == '\0') break;
    if (++n == 4096) break;  // long enough
  }
  dbg__quote(s, n, '"');
  if (s[n] != '\0') fputs("...", stderr);
}

// Prints one value of kind k stored at p.
static inline void dbg__val(dbg__kind k, const void* p) {
  switch (k) {
    case DBG__BOOL: fputs(*(const _Bool*)p ? "true" : "false", stderr); break;
    case DBG__CHAR: {
      char c = *(const char*)p;
      dbg__quote(&c, 1, '\'');
      fprintf(stderr, " %d", c);
      break;
    }
    case DBG__SCHAR: fprintf(stderr, "%d", *(const signed char*)p); break;
    case DBG__UCHAR: fprintf(stderr, "%u", *(const unsigned char*)p); break;
    case DBG__SHORT: fprintf(stderr, "%d", *(const short*)p); break;
    case DBG__USHORT: fprintf(stderr, "%u", *(const unsigned short*)p); break;
    case DBG__INT: fprintf(stderr, "%d", *(const int*)p); break;
    case DBG__UINT: fprintf(stderr, "%u", *(const unsigned*)p); break;
    case DBG__LONG: fprintf(stderr, "%ld", *(const long*)p); break;
    case DBG__ULONG: fprintf(stderr, "%lu", *(const unsigned long*)p); break;
    case DBG__LLONG: fprintf(stderr, "%lld", *(const long long*)p); break;
    case DBG__ULLONG:
      fprintf(stderr, "%llu", *(const unsigned long long*)p);
      break;
    case DBG__FLOAT: fprintf(stderr, "%g", (double)*(const float*)p); break;
    case DBG__DOUBLE: fprintf(stderr, "%.17g", *(const double*)p); break;
    case DBG__LDOUBLE: fprintf(stderr, "%Lg", *(const long double*)p); break;
    case DBG__STR: dbg__str(*(const char* const*)p); break;
    case DBG__VOIDP: {
      const void* q = *(const void* const*)p;
      if (q == NULL)
        fputs("NULL", stderr);
      else
        fprintf(stderr, "%p", q);
      break;
    }
    case DBG__UNKNOWN: fputs("?", stderr); break;
  }
}

static inline void dbg__head(const char* file, int line, const char* func,
                             const char* expr) {
  fflush(stdout);  // keep stdout/stderr output in order
  fprintf(stderr, "%s[%s:%d (%s)]%s %s%s%s = ", DBG__DIM, file, line, func,
          DBG__RESET, DBG__BOLD, expr, DBG__RESET);
}

static inline void dbg__type(const char* type) {
  fprintf(stderr, "  %s%s%s\n", DBG__GREEN, type, DBG__RESET);
}

static inline void dbg__seq(dbg__kind k, const void* data, size_t n) {
  fputc('[', stderr);
  for (size_t i = 0; i < n; ++i) {
    if (i == DBG__MAX_ELEMS) {
      fprintf(stderr, ", ... (%zu more)", n - i);
      break;
    }
    if (i) fputs(", ", stderr);
    dbg__val(k, (const char*)data + i * dbg__sizes[k]);
  }
  fputc(']', stderr);
}

// ------------------------------------------------- the actual printers --
//   kind:   the value's own kind (scalars, char*, void*)
//   pkind:  if it's a pointer, the kind it points to
//   cls:    __builtin_classify_type (5 = pointer, 12 = struct, 13 = union)
//   array:  >0 if the expression was a real array of that many bytes
static inline void dbg__print(const char* file, int line, const char* func,
                              const char* expr, const void* p, dbg__kind kind,
                              dbg__kind pkind, int cls, size_t size,
                              size_t array_bytes) {
  dbg__head(file, line, func, expr);
  if (array_bytes > 0 && kind != DBG__STR) {  // char arrays print as strings
    if (pkind != DBG__UNKNOWN) {
      size_t n = array_bytes / dbg__sizes[pkind];
      dbg__seq(pkind, *(const void* const*)p, n);
      fprintf(stderr, "  %s%s[%zu]%s\n", DBG__GREEN, dbg__type_names[pkind], n,
              DBG__RESET);
    } else {
      fprintf(stderr, "<array, %zu bytes>", array_bytes);
      dbg__type("(use dbg_arr / dbg_struct on the elements)");
    }
    return;
  }
  if (array_bytes > 0) {  // char array: print as a string
    dbg__val(kind, p);
    fprintf(stderr, "  %schar[%zu]%s\n", DBG__GREEN, array_bytes, DBG__RESET);
    return;
  }
  if (kind != DBG__UNKNOWN) {
    dbg__val(kind, p);
    dbg__type(dbg__type_names[kind]);
    return;
  }
  if (cls == 5) {  // a pointer
    const void* q = *(const void* const*)p;
    if (q == NULL) {
      fputs("NULL", stderr);
    } else {
      fprintf(stderr, "%p", q);
      if (pkind != DBG__UNKNOWN) {
        if (dbg__readable(q, dbg__sizes[pkind])) {
          fputs(" -> ", stderr);
          dbg__val(pkind, q);
        } else {
          fputs(" (dangling/unreadable!)", stderr);
        }
      }
    }
    if (pkind != DBG__UNKNOWN) {
      fprintf(stderr, "  %s%s*%s\n", DBG__GREEN, dbg__type_names[pkind],
              DBG__RESET);
    } else {
      dbg__type("pointer (use dbg_struct(*p) for a struct)");
    }
    return;
  }
  if (cls == 12 || cls == 13) {
    fprintf(stderr, "<%s, %zu bytes>", cls == 12 ? "struct" : "union", size);
    dbg__type("(use dbg_struct to see the fields)");
    return;
  }
  fprintf(stderr, "<%zu bytes>", size);
  dbg__type("?");
}

// printf-like sink for __builtin_dump_struct, so it writes to stderr.
__attribute__((format(printf, 1, 2))) static inline int dbg__eprintf(
    const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vfprintf(stderr, fmt, ap);
  va_end(ap);
  return n;
}

#pragma clang diagnostic pop

// ------------------------------------------------------------- macros --
#define DBG__CAT_(a, b) a##b
#define DBG__CAT(a, b) DBG__CAT_(a, b)

#ifdef DBG_DISABLE

#define dbg(...) DBG__CAT(DBG__OFF_, __VA_OPT__(1))(__VA_ARGS__)
#define DBG__OFF_() ((void)0)
#define DBG__OFF_1(x) __extension__({ __auto_type dbg__v = (x); dbg__v; })
#define dbg_arr(p, n) ((void)(p), (void)(n))
#define dbg_struct(s) ((void)(s))

#else

// dbg() -> DBG__HERE(), dbg(x) -> DBG__ONE(x)
#define dbg(...) DBG__CAT(DBG__ONE_, __VA_OPT__(1))(__VA_ARGS__)

#define DBG__ONE_()                                                  \
  (fflush(stdout), fprintf(stderr, "%s[%s:%d (%s)]%s\n", DBG__DIM, \
                           __FILE__, __LINE__, __func__, DBG__RESET))

#define DBG__ONE_1(x)                                                       \
  __extension__({                                                           \
    __auto_type dbg__v = (x);                                                      \
    dbg__print(__FILE__, __LINE__, __func__, #x, (const void*)&dbg__v,          \
               DBG__KIND(dbg__v),                                           \
               DBG__PKIND(dbg__v), __builtin_classify_type(dbg__v),         \
               /* size without sizeof, so clang-tidy doesn't see sizeof(char*) */ \
               (size_t)((const char*)(&dbg__v + 1) - (const char*)&dbg__v),  \
               __builtin_types_compatible_p(__typeof__(x), __typeof__(dbg__v))      \
                   ? 0                                                      \
                   : sizeof(struct { __typeof__(x) dbg__a; }));                                            \
    dbg__v;                                                                 \
  })

// dbg_arr(p, n): the n elements p points to.
#define dbg_arr(p, n)                                                     \
  __extension__({                                                         \
    __auto_type dbg__p = (p);                                                    \
    size_t dbg__n = (size_t)(n);                                          \
    dbg__kind dbg__k = DBG__PKIND(dbg__p);                                \
    dbg__head(__FILE__, __LINE__, __func__, #p "[0.." #n "]");            \
    if (dbg__p == NULL) {                                                 \
      fputs("NULL", stderr);                                              \
    } else if (dbg__k == DBG__UNKNOWN) {                                  \
      fputs("<unknown element type>", stderr);                            \
    } else if (!dbg__readable((const void*)dbg__p, dbg__n * dbg__sizes[dbg__k])) {     \
      fputs("(dangling/unreadable!)", stderr);                            \
    } else {                                                              \
      dbg__seq(dbg__k, (const void*)dbg__p, dbg__n);                               \
    }                                                                     \
    fprintf(stderr, "  %s%s[%zu]%s\n", DBG__GREEN,                        \
            dbg__type_names[dbg__k], dbg__n, DBG__RESET);                 \
  })

// dbg_struct(s): every field of the struct/union s (not a pointer to it).
#define dbg_struct(s)                                           \
  do {                                                          \
    dbg__head(__FILE__, __LINE__, __func__, #s);                \
    fputc('\n', stderr);                                        \
    _Pragma("clang diagnostic push")                            \
    _Pragma("clang diagnostic ignored \"-Wformat-pedantic\"")   \
    __builtin_dump_struct(&(s), dbg__eprintf);                  \
    _Pragma("clang diagnostic pop")                             \
  } while (0)

#endif  // DBG_DISABLE

#endif  // C_DBG_H
