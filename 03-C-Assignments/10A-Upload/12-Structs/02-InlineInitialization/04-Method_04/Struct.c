#include <stdio.h>

// DEFINING STRUCT
struct MyData
{
    int i;
    float f;
    double d;
    char c;
}; 

int main(void)
{
    struct MyData data_one = {30, 4.5f, 11.451995, 'A'};
    struct MyData data_two = {'P', 5.5f, 12.451995, 68};
    struct MyData data_three = {30,'M'};
    struct MyData data_four = {69};

    //Displaying Values Of The Data Members Of 'struct MyData'
    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i = %d\n", data_one.i);
    printf("f = %f\n", data_one.f);
    printf("d = %lf\n", data_one.d);
    printf("c = %c\n", data_one.c);

    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i = %d\n", data_two.i);
    printf("f = %f\n", data_two.f);
    printf("d = %lf\n", data_two.d);
    printf("c = %c\n", data_two.c);

    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i = %d\n", data_three.i);
    printf("f = %f\n", data_three.f);
    printf("d = %lf\n", data_three.d);
    printf("c = %c\n", data_three.c);

    printf("\n\n");
    printf("DATA MEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i = %d\n", data_four.i);
    printf("f = %f\n", data_four.f);
    printf("d = %lf\n", data_four.d);
    printf("c = %c\n", data_four.c);



    return(0);
}
