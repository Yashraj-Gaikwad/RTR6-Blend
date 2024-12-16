#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j;

    // code
    printf("\n");
    
    yag_i = 1;
    while (yag_i <= 10)
    {
        printf("i = %d \n", yag_i);
        
        yag_j = 1;
        while (yag_j <= 5)
        {
            printf("j = %d \n", yag_j);
            yag_j++;
        }
        yag_i++;
        printf("\n");
    }

    printf("\n");
    return (0);
}
