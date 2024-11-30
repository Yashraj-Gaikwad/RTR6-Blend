//

#include <stdio.h>

int main(void)
{
    // code
    printf("\n \n");
    printf("***************************");
    printf("\n \n");

    int yag_a = 13;
    printf("Integer Decimal Value of 'a' = %d \n", yag_a);
    printf("Integer Octal Value of 'a' = %o \n", yag_a);
    printf("Integer Hexadecimal Value of 'a' = %x \n", yag_a);
    printf("Integer Hexadecimal Value of 'a' = %X \n", yag_a);

    char yag_ch = 'A';
    printf("Character ch = %c \n", yag_ch);
    
    char yag_str[] = "Astromedicomp's Real Time Rendering Batch";
    printf("String str = %s \n\n", yag_str);

    long yag_num = 30121995L;
    printf("Long Integer = %ld \n\n", yag_num);

    unsigned int yag_b = 7;
    printf("Unsigned Int 'b' = %u \n\n", yag_b);

    float yag_f_num = 3012.1995f;
    printf("Floating point number with just %%f 'f_num' = %f \n", yag_f_num);
    printf("Floating point number with just %%4.2f 'f_num' = %4.2f \n", yag_f_num);
    printf("Floating point number with just %%6.5f 'f_num' = %6.5f \n", yag_f_num);

    double yag_d_pi = 3.14159265358979323846;

    printf("Double Precision Floating point number without Exponential = %g \n", yag_d_pi);
    
    printf("Double Precision Floating point number with Exponential = %e \n", yag_d_pi);
    printf("Double Precision Floating point number with Exponential = %E \n", yag_d_pi);
    
    printf("Double Hexadecimal Value of d_pi = %a \n", yag_d_pi);
    printf("Double Hexadecimal Value of d_pi = %A \n", yag_d_pi);

    printf("\n \n");
    printf("***************************");
    printf("\n \n");
    

    return (0);
}


