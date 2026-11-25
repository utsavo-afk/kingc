// chapter 02: dweight
// Name: dweight.c
// Purpose: calculate the dimensional weight of a box 12" x 10" x 8"
// Author: Utsav Ojha
#include <stdio.h>

int main(void) {
  int height, length, width, volume, weight;

  height = 8;
  length = 12;
  width = 10;
  volume = height * length * width;
  weight = (volume + 165) / 166;  // (a + b -1) / b is used to round up integers
                                  // commonly in systems programming

  printf("Dimension: %dx%dx%d\n", length, width, height);
  printf("Volume (cubic inches): %d\n", volume);
  printf("Dimensional weight (pounds): %d\n", weight);

  return 0;
}
