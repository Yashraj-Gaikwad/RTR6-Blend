#include <stdio.h>

struct MyData
{
    int i;
    float f;
    double d;
};

struct MyData data;

int main(void)
{
    int i_size_yag;
    int f_size_yag;
    int d_size_yag;
    int struct_MyData_size;

    data.i = 30;
    data.f = 11.45f;
    data.d = 1.2995;

    printf("\n\n");
    printf("DATAMEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i: %d\n", data.i);
    printf("f: %f\n", data.f);
    printf("d: %lf\n", data.d);

    i_size_yag = sizeof(data.i);
    f_size_yag = sizeof(data.f);
    d_size_yag = sizeof(data.d);

    printf("\n\n");
    printf("SIZES (in bytes) OF DATA MEMBERS OF 'struct MyData' ARE : \n\n");
    printf("Size of 'i': %d bytes\n", i_size_yag);
    printf("Size of 'f': %d bytes\n", f_size_yag);
    printf("Size of 'd': %d bytes\n", d_size_yag);

    struct_MyData_size = sizeof(struct MyData);

    printf("\n\n");
    printf("Size of 'struct MyData': %d bytes\n\n", struct_MyData_size);

    return(0);
}
