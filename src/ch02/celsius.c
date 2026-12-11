// chapter 02: celsius
#include <stdio.h>

#define FREEZING_PT 32.0f
#define SCALING_FACTOR (5.0f / 9.0f)

int main(void) {
  float fahrenheit, celsius;

  printf("Enter Fahrenheit temperature: ");
  scanf("%f", &fahrenheit);

  celsius = (fahrenheit - FREEZING_PT) * SCALING_FACTOR;

  printf("Celsius equivalent: %.1f\n", celsius);

  return 0;
}
