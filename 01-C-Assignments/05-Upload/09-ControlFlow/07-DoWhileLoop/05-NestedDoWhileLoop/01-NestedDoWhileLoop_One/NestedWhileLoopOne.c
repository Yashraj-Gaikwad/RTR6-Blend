#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j;

    // code
    printf("\n");
    
    yag_i = 1;

    do    
    {
        printf("i = %d \n", yag_i);
        
        yag_j = 1;

        do
        {
            printf("j = %d \n", yag_j);
            yag_j++;
        
        }while(yag_j <= 5);
       
        yag_i++;
        printf("\n");
    
    }while (yag_i <= 10);

    printf("\n");
    return (0);
}
