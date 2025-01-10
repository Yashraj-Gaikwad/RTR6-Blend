//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_a;

    // code
    printf("\n");
    yag_a = 9;

    // Non-zero positive value    
    if(yag_a)
    {
        printf("if-block 1: 'A' exists and has value = %d !!\n", yag_a);
    }

    yag_a = -5;
    // Non zero negative value
    if(yag_a)
    {
        printf("if-block 2: 'A' exists and has value = %d !!\n", yag_a);
    }

    yag_a = 0;
    // zero value
    if(yag_a)
    {
        printf("if-block 3: 'A' exists and has value = %d !!\n", yag_a);
    }

    printf("All Three If statements have been done \n");

    return (0);
}

