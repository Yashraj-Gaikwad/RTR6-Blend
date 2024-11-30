#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_i;
    char yag_ch;

    // code
    printf("\n");
    
    printf("Printing Even Digits 1 to 100: \n");
    printf("Enter Character Q or q to exit loop: \n");

    for(yag_i = 1; yag_i <= 100; yag_i++)
    {
        printf("\t %d \n", yag_i);
        yag_ch = getch();

        if(yag_ch == 'Q' || yag_ch == 'q')
        {
            break;
        }
        
    }

    printf("Exiting loop \n");
    printf("\n");
    return (0);
}
