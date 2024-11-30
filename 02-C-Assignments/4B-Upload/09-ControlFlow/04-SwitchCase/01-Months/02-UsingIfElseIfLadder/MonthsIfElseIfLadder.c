#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_num_month;

    // code
    printf("\n");
    printf("Enter No. of months : \n");
    scanf("%d", &yag_num_month);

    if (yag_num_month == 1)
        printf("Monther Number %d is January \n", yag_num_month);

    else if (yag_num_month == 2)
        printf("Monther Number %d is February \n", yag_num_month);

    else if (yag_num_month == 3)
        printf("Monther Number %d is March \n", yag_num_month);

    else if (yag_num_month == 4)
        printf("Monther Number %d is April \n", yag_num_month);

    else if (yag_num_month == 5)
        printf("Monther Number %d is May \n", yag_num_month);

    else if (yag_num_month == 6)
        printf("Monther Number %d is June \n", yag_num_month);

    else if (yag_num_month == 7)
        printf("Monther Number %d is July \n", yag_num_month);

    else if (yag_num_month == 8)
        printf("Monther Number %d is August \n", yag_num_month);

    else if (yag_num_month == 9)
        printf("Monther Number %d is September \n", yag_num_month);

    else if (yag_num_month == 10)
        printf("Monther Number %d is October \n", yag_num_month);

    else if (yag_num_month == 11)
        printf("Monther Number %d is November \n", yag_num_month);

    else if (yag_num_month == 12)
        printf("Monther Number %d is December \n", yag_num_month);

    else
        printf("Invalid Number %d Entered \n", yag_num_month);

    printf("If Else If Else ladder complete\n");

    return (0);
}
