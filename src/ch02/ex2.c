// chapter 02: ex2
#include <stdio.h>

#define PI 3.14159f

int main(void) {
  float radius = 0, volume = 0;

  printf("Enter the radius (cm): ");
  scanf("%f", &radius);

  volume = (0.4f / 0.3f) * PI * radius * radius;

  printf("Volume of sphere (cubic centimeter): %.2f\n", volume);

  return 0;
}
