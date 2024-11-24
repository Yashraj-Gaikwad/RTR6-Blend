//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_a;
    int yag_b;
    int yag_result;

    // code
    printf("\n \n");
    printf("Enter A number: ");
    scanf("%d", &yag_a);

    printf("\n \n");
    printf("Enter B number: ");
    scanf("%d", &yag_b);

    printf("\n \n");

    yag_result = yag_a + yag_b;
    printf("Addition of         A = %d and B = %d is %d \n", yag_a, yag_b, yag_result);

    yag_result = yag_a - yag_b;
    printf("Subtraction of      A = %d and B = %d is %d \n", yag_a, yag_b, yag_result);

    yag_result = yag_a * yag_b;
    printf("Multiplication of       A = %d and B = %d is %d \n", yag_a, yag_b, yag_result);

    yag_result = yag_a / yag_b;
    printf("Division of         A = %d and B = %d is %d \n", yag_a, yag_b, yag_result);

    yag_result = yag_a % yag_b;
    printf("Mod of     A = %d and B = %d is %d \n", yag_a, yag_b, yag_result);

    printf("\n\n");
    
    return (0);
}

