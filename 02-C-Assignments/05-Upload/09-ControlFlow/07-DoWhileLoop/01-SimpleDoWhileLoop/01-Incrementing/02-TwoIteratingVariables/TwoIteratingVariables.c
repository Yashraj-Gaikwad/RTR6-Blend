#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j;
    
    // code
    printf("\n");
    
    printf("Printing Digits 1 to 10 and 10 to 100: \n");

    yag_i = 1;
    yag_j = 10;
    
    do
    {
        printf("\t %d \t %d \n", yag_i, yag_j);
        yag_i++, yag_j+=10;
    }while(yag_i <= 10, yag_j <= 100);
    

    printf("\n");
    return (0);
}
