// chapter 01: uninit.c
#include <stdio.h>

int main(void) {
  int i = 0;
  float x = 0.0;
  printf("%d %f", i, x);
}
