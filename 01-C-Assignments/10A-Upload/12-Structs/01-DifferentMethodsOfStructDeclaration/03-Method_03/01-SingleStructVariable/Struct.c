#include <stdio.h>

int main(void)
{
    // DEFINING STRUCT
    struct MyData
    {
        int i;
        float f;
        double d;
        char c;
    } data_yag; // Declaring a single struct variable of type 'struct MyData' globally

    // variable declarations
    int i_size_yag;
    int f_size_yag;
    int d_size_yag;
    int struct_MyData_size_yag;

    // code
    // Assigning Data Values To The Data Members Of 'struct MyData'
    data_yag.i = 30;
    data_yag.f = 11.45f;
    data_yag.d = 1.2995;

    // Displaying Values Of The Data Members Of 'struct MyData'
    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i = %d\n", data_yag.i);
    printf("f = %f\n", data_yag.f);
    printf("d = %lf\n", data_yag.d);

    // Calculating Sizes (In Bytes) Of The Data Members Of 'struct MyData'
    i_size_yag = sizeof(data_yag.i);
    f_size_yag = sizeof(data_yag.f);
    d_size_yag = sizeof(data_yag.d);

    // Displaying Sizes (In Bytes) Of The Data Members Of 'struct MyData'
    printf("\n\n");
    printf("SIZES (in bytes) OF DATA MEMBERS OF 'struct MyData' ARE : \n\n");
    printf("Size of 'i' = %d bytes\n", i_size_yag);
    printf("Size of 'f' = %d bytes\n", f_size_yag);
    printf("Size of 'd' = %d bytes\n", d_size_yag);

    // Calculating Size (In Bytes) Of the entire 'struct Mydata'
    struct_MyData_size_yag = sizeof(struct MyData);

    // Displaying Sizes (In Bytes) Of the entire 'struct Mydata'
    printf("\n\n");
    printf("Size of 'struct MyData' : %d bytes\n\n", struct_MyData_size_yag);

    return (0);
}
