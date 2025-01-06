#include <stdio.h>

int main(void) {
    // Variable declarations
    int length_yag, breadth_yag, area_yag;

    // Define the Rectangle structure with an embedded MyPoint structure
    struct Rectangle {
        struct MyPoint {
            int x;
            int y;
        } point_01, point_02;
    } rect = { {2, 3}, {5, 6} }; // Inline initialization of the rectangle

    // Code to calculate length and breadth
    length_yag = rect.point_02.y - rect.point_01.y;
    if (length_yag < 0)
        length_yag = -length_yag; // Ensure length is positive

    breadth_yag = rect.point_02.x - rect.point_01.x;
    if (breadth_yag < 0)
        breadth_yag = -breadth_yag; // Ensure breadth is positive

    area_yag = length_yag * breadth_yag;

    // Print results
    printf("\n\n");
    printf("Length Of Rectangle = %d\n\n", length_yag);
    printf("Breadth Of Rectangle = %d\n\n", breadth_yag);
    printf("Area Of Rectangle = %d\n\n", area_yag);

    return 0;
}
