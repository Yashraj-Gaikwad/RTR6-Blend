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

    switch (yag_option)
    {
        // FALL THROUGH
    case 'A':
    case 'a':
        yag_result = yag_a + yag_b;
        printf("Addition of A = %d and B = %d Gives result %d \n", yag_a, yag_b, yag_result);

        break;

    case 'S':
    case 's':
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

        break;

    case 'M':
    case 'm':
        yag_result = yag_a * yag_b;
        printf("Multiplication of A = %d and B = %d Gives result %d \n", yag_a, yag_b, yag_result);

        break;

    case 'D':
    case 'd':

        printf("Enter Option in character: \n");
        printf("Enter Option 'Q' or 'q' or '/' for quotient upon division : \n");
        printf("Enter Option 'R' or 'r' or '%%' for remainder upon division : \n");

        printf("Enter option: ");
        yag_option_division = getch();
        printf("\n");

        switch (yag_option_division)
        {
        case 'Q':
        case 'q':
        case '/':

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

            break;

        case 'R':
        case 'r':
        case '%':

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

            break;

            default:
                printf("Invalid character \n");
            break;
        }

        break;

    default:
        printf("Invalid character \n");
        break;
    }

    printf("Switch case block complete \n");

    return (0);
}
