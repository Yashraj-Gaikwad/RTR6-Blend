#include <stdio.h>

// Defining struct
struct MyData
{
    int *ptr_i;     // Pointer to an integer
    int i;          // Integer variable

    float *ptr_f;   // Pointer to a float
    float f;        // Float variable

    double *ptr_d;  // Pointer to a double
    double d;       // Double variable
};

int main(void)
{
    // Variable declarations
    struct MyData data;

    // Code to assign values and set pointers
    data.i = 9;
    data.ptr_i = &data.i;

    data.f = 11.45f;
    data.ptr_f = &data.f;

    data.d = 30.121995;
    data.ptr_d = &data.d;

    // Displaying values and addresses
    printf("\n\n");
    printf("i = %d\n", *(data.ptr_i));
    printf("Address Of 'i' = %p\n", (void*)data.ptr_i);

    printf("\n\n");
    printf("f = %f\n", *(data.ptr_f));
    printf("Address Of 'f' = %p\n", (void*)data.ptr_f);

    printf("\n\n");
    printf("d = %lf\n", *(data.ptr_d));
    printf("Address Of 'd' = %p\n", (void*)data.ptr_d);

    return 0;
}
