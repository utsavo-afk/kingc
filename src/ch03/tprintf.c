// chapter 03: tprintf
#include <stdio.h>

int main(void) {
  int i;
  float x;

  i = 40;
  x = 839.21f;

  // conversion specifications
  printf("|%d|%5d|%-5d|%5.3d|\n", i, i, i, i);
  printf("|%10.3f|%10.3e|%-10g|\n", x, x, x);

  // escape seq
  printf("Item\tUnit\tPurchase\n\tPrice\tDate\n");
  printf("\"Hello\"\n");
  printf("\\\n");

  return 0;
}
