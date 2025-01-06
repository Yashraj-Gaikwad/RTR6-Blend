#include <stdio.h>

// DEFINING STRUCT
struct MyData
{
    int i;
    float f;
    double d;
    char c;
}; 

struct MyData data_yag = {3, 2.5f, 1.151995, 'Y'}; //Declaring a single struct variable of type 'struct MyData' globally

int main(void)
{
    //Displaying Values Of The Data Members Of 'struct MyData'
    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i = %d\n", data_yag.i);
    printf("f = %f\n", data_yag.f);
    printf("d = %lf\n", data_yag.d);
    printf("c = %c\n", data_yag.c);

    return(0);
}
