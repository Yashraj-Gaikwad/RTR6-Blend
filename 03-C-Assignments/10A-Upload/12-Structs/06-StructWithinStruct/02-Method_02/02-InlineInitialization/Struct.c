#include <stdio.h>

struct MyPoint {
    int x;
    int y;
};

struct Rectangle {
    struct MyPoint point_01;
    struct MyPoint point_02;
} rect = { {2, 3}, {5, 6} }; // Inline initialization of the Rectangle

int main(void) {
    int length_yag, breadth_yag, area_yag;

    length_yag = rect.point_02.y - rect.point_01.y;
    if (length_yag < 0)
        length_yag = length_yag * -1;

    breadth_yag = rect.point_02.x - rect.point_01.x;
    if (breadth_yag < 0)
        breadth_yag = breadth_yag * -1;

    area_yag = length_yag * breadth_yag;

    printf("\n\n");
    printf("Length Of Rectangle= %d\n\n", length_yag);
    printf("Breadth Of Rectangle= %d\n\n", breadth_yag);
    printf("Area Of Rectangle= %d\n\n", area_yag);

    return 0;
}
