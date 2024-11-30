#include <stdio.h>

int main(void)
{
    // variable declarations
    char yag_option, yag_ch = '\0';

    // code
    printf("\n");
    printf("Once the infinite loop begins, press Q or q to quit the loop \n");

    do 
    {
        // infinite loop
        do
        {
            printf("In loop.. \n");
            yag_ch = getch();
            
        }while(yag_ch != 'Q' && yag_ch != 'q');

        printf("\n");
        printf("Exiting loop \n");
        printf("Do you want to begin again? ");
        yag_option = getch();

    }while(yag_option == 'Y' || yag_option == 'y');


    
    return (0);
}
