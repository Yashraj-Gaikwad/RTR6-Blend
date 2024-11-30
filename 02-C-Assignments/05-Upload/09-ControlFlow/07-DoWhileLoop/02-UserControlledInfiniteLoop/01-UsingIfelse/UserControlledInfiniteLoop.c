#include <stdio.h>

int main(void)
{
    // variable declarations
    char yag_option, yag_ch = '\0';

    // code
    printf("\n");

    printf("Once the infinite loop begins, press Q or q to quit the loop \n");

    printf("Enter Y or y to initiate user controlled infite loop: \n");

    printf("\n");
    yag_option = getch();

    if (yag_option == 'Y' || yag_option == 'y')
    {

        // infinite loop
        
        do
        {
            printf("In loop.. \n");
            yag_ch = getch();
            if(yag_ch == 'Q' || yag_ch == 'q')
                break;
        
        }while(1);
    }

    else
        printf("Try again \n");

    printf("\n");
    printf("Exiting loop \n");
    return (0);
}
