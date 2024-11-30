#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j;

    // code

    for (yag_i = 1; yag_i <= 20; yag_i++)
    {
        for (yag_j = 1; yag_j <= 20; yag_j++)
        {

            if (yag_j > yag_i) // even
            {
                break;
            }
            else
            {
                printf("* ");
            }
        }

        printf("\n");
    }

    printf("\n");
    return (0);
}
