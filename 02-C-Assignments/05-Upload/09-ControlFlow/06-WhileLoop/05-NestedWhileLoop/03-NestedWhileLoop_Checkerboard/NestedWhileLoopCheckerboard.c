#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j, yag_c;

    // code
    printf("\n");

    // rows
    yag_i = 0;
    while (yag_i < 64)
    {

        // columns
        yag_j = 0;
        while (yag_j < 64)
        {
            // Bitwise AND and Logical XOR
            // checks if 4th bit from right is not set to 0
            yag_c = ((yag_i & 0x8) == 0) ^ ((yag_j & 0x8) == 0);

            if(yag_c == 0)
                printf("  ");
            
            if(yag_c == 1)
                printf("*  ");

            yag_j++;
        }
        printf("\n");
        yag_i++;
    }

    printf("\n");
    return (0);
}
