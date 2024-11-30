#include <stdio.h>


int main(void)
{
    // variable declarations
    int yag_i;
    
    // code
    printf("\n");
    
    printf("Printing Digits 10 to 1: \n");

    yag_i = 10;
    
    do
    {
        printf("\t %d \n", yag_i);
        yag_i--;
    }while(yag_i >= 1);
    

    printf("\n");
    return (0);
}
