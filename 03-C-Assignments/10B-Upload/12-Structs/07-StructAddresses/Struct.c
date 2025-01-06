#include <stdio.h>

struct MyData {
    int i;
    float f;
    double d;
    char c;
};

int main(void) {
    // Variable declarations
    struct MyData data;

    // Assigning data values to the members of 'struct MyData'
    data.i = 30;
    data.f = 11.45f;
    data.d = 1.2995;
    data.c = 'A';

    // Displaying values of the data members of 'struct MyData'
    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE:\n\n");
    printf("i: %d\n", data.i);
    printf("f: %f\n", data.f);
    printf("d: %lf\n", data.d);
    printf("c: %c\n\n", data.c);

    printf("\n\n");
    printf("ADDRESSES OF DATA MEMBERS OF 'struct MyData' ARE:\n");
    printf("'i' Occupies Address: %p\n", (void*)&data.i);
    printf("'f' Occupies Address: %p\n", (void*)&data.f);
    printf("'d' Occupies Address: %p\n", (void*)&data.d);
    printf("'c' Occupies Address: %p\n\n", (void*)&data.c);

    printf("Starting Address Of 'struct MyData' variable 'data': %p\n\n", (void*)&data);

    return 0;
}
