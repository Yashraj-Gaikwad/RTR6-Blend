//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_a = 5;
    int yag_b = 10;

    // code
    printf("\n \n");
    printf("A = %d \n", yag_a);
    printf("A = %d \n", yag_a++);
    printf("A = %d \n", yag_a);
    printf("A = %d \n\n", ++yag_a);

    printf("B = %d \n", yag_b);
    printf("B = %d \n", yag_b--);
    printf("B = %d \n", yag_b);
    printf("B = %d \n\n", --yag_b);

    return (0);
}

