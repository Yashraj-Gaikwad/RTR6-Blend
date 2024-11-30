#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j, yag_c;

    // code
    printf("\n");

    // rows
    for (yag_i = 1; yag_i < 64; yag_i++)
    {

        // columns
        for (yag_j = 0; yag_j < 64; yag_j++)
        {
            // Bitwise AND and Logical XOR
            // checks if 4th bit from right is not set to 0
            yag_c = ((yag_i & 0x8) == 0) ^ ((yag_j & 0x8) == 0);

            if(yag_c == 0)
                printf("  ");
            
            if(yag_c == 1)
                printf("*  ");
        }
        printf("\n");
    }

    printf("\n");
    return (0);
}
