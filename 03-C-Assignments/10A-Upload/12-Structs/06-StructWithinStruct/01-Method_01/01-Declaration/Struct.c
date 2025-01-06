#include <stdio.h>

struct Rectangle
{
    struct MyPoint
    {
        int x;
        int y;
    } point_01, point_02;
} rect;

int main(void)
{
    // Example usage: Assigning values to the points in the rectangle
    rect.point_01.x = 10;
    rect.point_01.y = 20;

    rect.point_02.x = 30;
    rect.point_02.y = 40;

    // Displaying the points
    printf("Point 01: (%d, %d)\n", rect.point_01.x, rect.point_01.y);
    printf("Point 02: (%d, %d)\n", rect.point_02.x, rect.point_02.y);

    return 0;
}
