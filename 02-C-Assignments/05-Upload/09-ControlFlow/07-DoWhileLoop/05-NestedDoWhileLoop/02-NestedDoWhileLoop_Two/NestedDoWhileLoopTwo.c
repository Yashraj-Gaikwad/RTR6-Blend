#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i, yag_j, yag_k;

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

            yag_k = 1;
            
            do
            {
                printf("k = %d \n", yag_k);
                yag_k++;
            
            }while (yag_k <= 3);
            
            printf("\n");
            yag_j++;
        
        }while (yag_j <= 5);

        printf("\n");
        yag_i++;
    
    }while(yag_i <= 10);

    printf("\n");
    return (0);
}
