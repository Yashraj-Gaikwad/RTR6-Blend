#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j, yag_c;

    // code
    printf("\n");

    // rows
    yag_i = 0;
    
    do
    {

        // columns
        yag_j = 0;
        
        do
        {
            // Bitwise AND and Logical XOR
            // checks if 4th bit from right is not set to 0
            yag_c = ((yag_i & 0x8) == 0) ^ ((yag_j & 0x8) == 0);

            if(yag_c == 0)
                printf("  ");
            
            if(yag_c == 1)
                printf("* ");

            yag_j++;
        
        }while (yag_j < 64);
        
        printf("\n \n");
        yag_i++;
    
    }while (yag_i < 64);

    printf("\n");
    return (0);
}
