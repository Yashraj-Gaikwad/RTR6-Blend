#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i;
    
    // code
    printf("\n");
    
    printf("Printing Even Digits 0 to 100: \n");

    for(yag_i = 0; yag_i <= 100; yag_i++)
    {
        if(yag_i % 2 != 0)
        {
            continue;
        }
        else
        {
            printf("\t %d \n", yag_i);
        }
    }
    

    printf("\n");
    return (0);
}
