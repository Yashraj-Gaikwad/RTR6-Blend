//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j;
    char yag_ch_01, yag_ch_02;

    int yag_a, yag_result_int;
    float yag_f, yag_result_float;

    int yag_i_explicit;
    float yag_f_explicit;

    // code
    printf("\n");

    // Interconversion and implicit tyoe casting between char and int types
    yag_i = 70;
    yag_ch_01 = yag_i;
    printf("I = %d \n", yag_i);
    printf("Character 1 (after ch_01 = i) = %c \n", yag_ch_01);

    yag_ch_02 = 'Q';
    yag_j = yag_ch_02;
    printf("Character 2 = %c \n", yag_ch_02);
    printf("J = %d \n", yag_j);

    // Implicit conversion of int to float
    yag_a = 5;
    yag_f = 7.8f;
    yag_result_float = yag_a + yag_f;
    printf("Integer a = %d and floating point number %f added gives floating-point Sum = %f \n", yag_a, yag_f, yag_result_float);

    yag_result_int = yag_a + yag_f;
    printf("Integer a = %d and floating point number %f added gives integer Sum = %d \n", yag_a, yag_f, yag_result_int);

    // Explicit type casting using cast operator
    yag_f_explicit = 30.121995f;
    yag_i_explicit = (int)yag_f_explicit;

    printf("Floating point number which will be type casted explicitly = %f  \n", yag_f_explicit);
    printf("Resultant Integer After Explicit Type Casting of %f = %d \n", yag_f_explicit, yag_i_explicit);

    return (0);
}


