// What the sanitizers catch: run with `make run FILE=src/examples/asan_demo.c`
// and pass a number to pick a bug, e.g. `make run FILE=... ARGS=2`.
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  long which = argc > 1 ? strtol(argv[1], NULL, 10) : 1;
  switch (which) {
    case 1: {  // out-of-bounds write on the heap
      int *a = malloc(3 * sizeof *a);
      a[3] = 42;
      free(a);
      break;
    }
    case 2: {  // use after free
      int *a = malloc(sizeof *a);
      free(a);
      printf("%d\n", *a);
      break;
    }
    case 3: {  // signed integer overflow (undefined behaviour)
      int x = INT_MAX;
      x += argc;
      printf("%d\n", x);
      break;
    }
    case 4: {  // memory leak (reported when the program exits)
      int *a = malloc(100 * sizeof *a);
      a[0] = 1;
      break;
    }
    default:
      printf("pick 1-4\n");
  }
  return 0;
}
