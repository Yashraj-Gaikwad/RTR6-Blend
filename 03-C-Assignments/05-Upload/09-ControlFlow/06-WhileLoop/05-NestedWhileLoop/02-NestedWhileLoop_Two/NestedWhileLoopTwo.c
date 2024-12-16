#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j, yag_k;

    // code
    printf("\n");
    
    yag_i = 1;
    while(yag_i <= 10)
    {
        printf("i = %d \n", yag_i);

        yag_j = 1;
        while (yag_j <= 5)
        {
            printf("j = %d \n", yag_j);

            yag_k = 1;
            while (yag_k <= 5)
            {
                printf("k = %d \n", yag_k);
                yag_k++;
            }
            printf("\n");
            yag_j++;
        }

        printf("\n");
        yag_i++;
    }

    printf("\n");
    return (0);
}
