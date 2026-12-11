// chapter 02: dweight3
#include <stdio.h>

#define INCHES_PER_POUND \
  166  // macro definition (without any computation; if has computation we wrap
       // in parentheses)

int main(void) {
  int length, width, height, volume, weight;

  printf("Enter the height: ");
  scanf("%d", &height);
  printf("Enter the length: ");
  scanf("%d", &length);
  printf("Enter the width: ");
  scanf("%d", &width);

  volume = length * width * height;
  weight = (volume + (INCHES_PER_POUND - 1) / INCHES_PER_POUND);

  printf("Volume (cubic inches): %d\n", volume);
  printf("Dimensional weight (pounds): %d\n", weight);
  return 0;
}
