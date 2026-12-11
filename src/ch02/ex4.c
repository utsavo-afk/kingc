// chapter 02: ex4
#include <stdio.h>

int main(void) {
  float amount = 0.0f, tax = 0.0f;

  printf("Enter an amount: ");
  scanf("%f", &amount);
  printf("__________________\n");

  tax = (5.0f / 100.0f) * amount;

  printf("With tax added: $%000.2f", amount + tax);

  return 0;
}
