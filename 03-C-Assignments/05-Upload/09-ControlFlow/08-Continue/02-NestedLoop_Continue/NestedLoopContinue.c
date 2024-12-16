#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j;

    // code
    printf("Outer loop prints odd numbers between 1 and 10. \n");
    printf("Inner loop prints even numbers between 1 and 10 for every odd number. \n");

    for (yag_i = 1; yag_i <= 10; yag_i++)
    {
        if (yag_i % 2 != 0) // odd
        {
            printf("i = %d \n", yag_i);

            for (yag_j = 1; yag_j <= 10; yag_j++)
            {
                if(yag_j % 2 == 0)  // even
                {
                    printf("j = %d \n", yag_j);
                }
                else
                {
                    continue;
                }
            }
            printf("\n");
        }

        else
        {
            continue;
        }
    }

    printf("\n");
    return (0);
}
