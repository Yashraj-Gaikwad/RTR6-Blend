#include <stdio.h>
#include <conio.h>

int main(void)
{
    // variable declarations
    int yag_a, yag_b;
    int yag_result;
    char yag_option;
    char yag_option_division;

    // code
    printf("\n");
    printf("Enter Value for 'A' : \n");
    scanf("%d", &yag_a);

    printf("Enter Value for 'B' : \n");
    scanf("%d", &yag_b);

    printf("Enter Option in character: \n");
    printf("'A' or 'a' For Addition: \n");
    printf("'S' or 's' For Subtraction: \n");
    printf("'M' or 'm' For Multiplication: \n");
    printf("'D' or 'd' For Division: \n");

    printf("Enter Option: ");
    yag_option = getch();

    printf("\n");

    if (yag_option == 'A' || yag_option == 'a')
    {
        yag_result = yag_a + yag_b;
        printf("Addition of A = %d and B = %d Gives result %d \n", yag_a, yag_b, yag_result);
    }

    else if (yag_option == 'S' || yag_option == 's')
    {

        if (yag_a >= yag_b)
        {
            yag_result = yag_a - yag_b;
            printf("Subtraction of A = %d and B = %d Gives result %d \n", yag_a, yag_b, yag_result);
        }

        else
        {
            yag_result = yag_b - yag_a;
            printf("Subtraction of B = %d and A = %d Gives result %d \n", yag_a, yag_b, yag_result);
        }
    }

    else if (yag_option == 'M' || yag_option == 'm')
    {

        yag_result = yag_a * yag_b;
        printf("Multiplication of A = %d and B = %d Gives result %d \n", yag_a, yag_b, yag_result);
    }

    else if (yag_option == 'D' || yag_option == 'd')
    {

        printf("Enter Option in character: \n");
        printf("Enter Option 'Q' or 'q' or '/' for quotient upon division : \n");
        printf("Enter Option 'R' or 'r' or '%%' for remainder upon division : \n");

        printf("Enter option: ");
        yag_option_division = getch();
        printf("\n");

        if (yag_option_division == 'Q' || yag_option_division == 'q' || yag_option_division == '/')
        {

            if (yag_a >= yag_b)
            {
                yag_result = yag_a / yag_b;
                printf("Division of A = %d and B = %d Gives result %d \n", yag_a, yag_b, yag_result);
            }

            else
            {
                yag_result = yag_b / yag_a;
                printf("Division of B = %d and A = %d Gives result %d \n", yag_a, yag_b, yag_result);
            }
        }

        if (yag_option_division == 'R' || yag_option_division == 'r' || yag_option_division == '%')
        {
            if (yag_a >= yag_b)
            {
                yag_result = yag_a % yag_b;
                printf("Division of A = %d and B = %d Gives remainder %d \n", yag_a, yag_b, yag_result);
            }

            else
            {
                yag_result = yag_b % yag_a;
                printf("Division of B = %d and A = %d Gives remainder %d \n", yag_a, yag_b, yag_result);
            }
        }

        else
        {
            printf("Invalid character \n");
        }
    }

    else
    {
        printf("Invalid character \n");
    }

    printf("If- Else-If- Else ladder  complete \n");

    return (0);
}
