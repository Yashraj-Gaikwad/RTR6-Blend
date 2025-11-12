#include <stdio.h>


int main(void)
{
    // variable declarations
    int yag_i_num, yag_num, yag_i;
    
    // code
    printf("\n");
    
    printf("Enter an integer value from which iteration must begin: \n");
    scanf("%d", &yag_i_num);

    printf("How many digits do you want to print from %d onwards? : ", yag_i_num);
    scanf("%d", &yag_num);

    printf("Printing digits %d to %d: \n", yag_i_num, yag_i_num + yag_num);

    yag_i = yag_i_num;
    
    do
    {
        printf("\t %d \n", yag_i);
        yag_i++;
    }while(yag_i <= yag_i_num + yag_num);
    

    printf("\n");
    return (0);
}
