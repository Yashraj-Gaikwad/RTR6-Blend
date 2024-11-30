#include <stdio.h>

int main(void)
{
    //variable declarations
    int yag_i = 5;
    float yag_f = 3.9f;
    double yag_d = 8.041997;
    char yag_c = 'A';

    //code
    printf("\n\n");

    printf("i = %d \n", yag_i);
    printf("f = %f \n", yag_f);
    printf("d = %lf \n", yag_d);
    printf("c = %c \n", yag_c);

    printf("\n\n");

    yag_i = 43;
    yag_f = 6.54f;
    yag_d = 26.1294;
    yag_c = 'P';

    printf("i = %d \n", yag_i);
    printf("f = %f \n", yag_f);
    printf("d = %lf \n", yag_d);
    printf("c = %c \n", yag_c);

    printf("\n\n");
    
    return(0);
    
}