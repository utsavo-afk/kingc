// Tour of dbg(): run it with `make run FILE=src/examples/dbg_demo.c`.
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#include "dbg.h"  // optional: the Makefile already force-includes it

struct point {
  double x;
  double y;
};

struct node {  // a tiny linked list
  int value;
  struct node *next;
};

enum color { RED, GREEN, BLUE };

static int square(int n) { return n * n; }

int main(void) {
  dbg();  // just "file:line (function)"

  int answer = 42;
  double pi = acos(-1.0);
  char c = 'A';
  bool ok = true;
  const char *name = "Dennis";
  unsigned long big = 1UL << 40;
  dbg(answer);
  dbg(pi);
  dbg(c);
  dbg(ok);
  dbg(name);
  dbg(big);

  int arr[] = {3, 1, 4, 1, 5, 9, 2, 6};
  char word[16] = "hello\tworld";
  const char *words[] = {"alpha", "beta", "gamma"};
  dbg(arr);
  dbg(word);
  dbg(words);

  int *p = &answer;
  int *null_ptr = NULL;
  dbg(p);
  dbg(null_ptr);

  double *heap = malloc(4 * sizeof *heap);
  for (int i = 0; i < 4; ++i) heap[i] = i * 0.5;
  dbg_arr(heap, 4);  // a pointer doesn't know its length, so you pass it
  free(heap);

  struct point pt = {.x = 1.5, .y = -2};
  dbg(pt);         // structs: dbg() only knows the size...
  dbg_struct(pt);  // ...dbg_struct() shows every field

  struct node third = {3, NULL}, second = {2, &third}, first = {1, &second};
  dbg_struct(first);

  enum color col = GREEN;
  dbg(col);  // enums print as their number

  // dbg returns its argument, so you can wrap any expression:
  int y = dbg(square(answer)) + 1;
  dbg(y);
  return 0;
}
