#include <stdio.h>

// Function declaration
void MathematicalOperations(int x, int y, int *sum, int *difference, int *product, int *quotient, int *remainder);

int main(void)
{
    // Variable declarations
    int a;
    int b;
    int answer_sum;
    int answer_difference;
    int answer_product;
    int answer_quotient;
    int answer_remainder;

    // Code to get user input
    printf("\n\n");
    printf("Enter Value Of 'A': ");
    scanf("%d", &a);

    printf("\n\n");
    printf("Enter Value Of 'B': ");
    scanf("%d", &b);

    // Call the function to perform mathematical operations
    MathematicalOperations(a, b, &answer_sum, &answer_difference, &answer_product, &answer_quotient, &answer_remainder);

    // Displaying results
    printf("\n\n****** RESULTS ******:\n\n");
    printf("Sum = %d\n\n", answer_sum);
    printf("Difference = %d\n\n", answer_difference);
    printf("Product = %d\n\n", answer_product);
    
    // Check for division by zero before displaying quotient and remainder
    if (b != 0) {
        printf("Quotient = %d\n\n", answer_quotient);
        printf("Remainder = %d\n\n", answer_remainder);
    } else {
        printf("Quotient and Remainder cannot be calculated (division by zero).\n\n");
    }

    return 0;
}

void MathematicalOperations(int x, int y, int *sum, int *difference, int *product, int *quotient, int *remainder)
{
    // Perform calculations and store results in the provided pointers
    *sum = x + y;                 // Value at address 'sum' = (x + y)
    *difference = x - y;         // Value at address 'difference' = (x - y)
    *product = x * y;            // Value at address 'product' = (x * y)

    if (y != 0) {                 // Check for division by zero
        *quotient = x / y;       // Value at address 'quotient' = (x / y)
        *remainder = x % y;      // Value at address 'remainder' = (x % y)
    } else {
        *quotient = 0;           // Set quotient to 0 if division by zero
        *remainder = 0;          // Set remainder to 0 if division by zero
    }
}
