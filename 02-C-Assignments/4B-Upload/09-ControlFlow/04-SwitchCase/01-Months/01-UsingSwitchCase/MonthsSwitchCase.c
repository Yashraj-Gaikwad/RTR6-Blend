#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_num_month;

    // code
    printf("\n");
    printf("Enter No. of months : \n");
    scanf("%d", &yag_num_month);

    switch(yag_num_month)
    {
        case 1:
            printf("Monther Number %d is January \n", yag_num_month);
        break;

        case 2:
            printf("Monther Number %d is February \n", yag_num_month);
        break;

        case 3:
            printf("Monther Number %d is March \n", yag_num_month);
        break;

        case 4:
            printf("Monther Number %d is April \n", yag_num_month);
        break;

        case 5:
            printf("Monther Number %d is May \n", yag_num_month);
        break;

        case 6:
            printf("Monther Number %d is June \n", yag_num_month);
        break;

        case 7:
            printf("Monther Number %d is July \n", yag_num_month);
        break;

        case 8:
            printf("Monther Number %d is August \n", yag_num_month);
        break;


        case 9:
            printf("Monther Number %d is September \n", yag_num_month);
        break;


        case 10:
            printf("Monther Number %d is October \n", yag_num_month);
        break;


        case 11:
            printf("Monther Number %d is November \n", yag_num_month);
        break;

        case 12:
            printf("Monther Number %d is December \n", yag_num_month);
        break;

        default:
            printf("Invalid Number %d Entered \n", yag_num_month);
        break;
    }

    printf("Switch case block complete\n");

    return (0);
}

