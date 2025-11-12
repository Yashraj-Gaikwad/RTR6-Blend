#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j, yag_k;

    // code
    printf("\n");

    for (yag_i = 1; yag_i <= 10; yag_i++)
    {
        printf("i = %d \n", yag_i);

        for (yag_j = 1; yag_j <= 5; yag_j++)
        {
            printf("j = %d \n", yag_j);

            for (yag_k = 1; yag_k <= 5; yag_k++)
            {
                printf("k = %d \n", yag_k);
            }
            printf("\n");
        }

        printf("\n");
    }

    printf("\n");
    return (0);
}
