#include <stdio.h>
#include <stdlib.h>

// Function declarations
void MathematicalOperations(int, int, int *, int *, int *, int *, int *);

int main(void) {
    // Variable declaration
    int a;
    int b;

    int *answer_sum = NULL;
    int *answer_difference = NULL;
    int *answer_product = NULL;
    int *answer_quotient = NULL;
    int *answer_remainder = NULL;

    // Code
    printf("\n\n");
    printf("Enter Value Of A : ");
    scanf("%d", &a);

    printf("\n\n");
    printf("Enter Value Of B : ");
    scanf("%d", &b);

    // Allocating memory for out parameters
    answer_sum = (int *)malloc(sizeof(int));
    if (answer_sum == NULL) {
        printf("Could Not Allocate Memory For answer_sum. Exiting Now...\n\n");
        exit(9);
    }

    answer_difference = (int *)malloc(sizeof(int));
    if (answer_difference == NULL) {
        printf("Could Not Allocate Memory For answer_difference. Exiting Now...\n\n");
        exit(9);
    }

    answer_product = (int *)malloc(sizeof(int));
    if (answer_product == NULL) {
        printf("Could Not Allocate Memory For answer_product. Exiting Now...\n\n");
        exit(9);
    }

    answer_quotient = (int *)malloc(sizeof(int));
    if (answer_quotient == NULL) {
        printf("Could Not Allocate Memory For answer_quotient. Exiting Now...\n\n");
        exit(9);
    }

    answer_remainder = (int *)malloc(sizeof(int));
    if (answer_remainder == NULL) {
        printf("Could Not Allocate Memory For answer_remainder. Exiting Now...\n\n");
        exit(9);
    }

    // Calling the function to perform mathematical operations
    MathematicalOperations(a, b, answer_sum, answer_difference, answer_product, answer_quotient, answer_remainder);

    // Displaying results
    printf("\n\n****** RESULTS ***** \n\n");
    printf("Sum = %d\n\n", *answer_sum);
    printf("Difference = %d\n\n", *answer_difference);
    printf("Product = %d\n\n", *answer_product);
    printf("Quotient = %d\n\n", *answer_quotient);
    printf("Remainder = %d\n\n", *answer_remainder);

    // Freeing allocated memory
    if (answer_remainder) {
        free(answer_remainder);
        answer_remainder = NULL;
        printf("Memory Allocated For answer_remainder Successfully Freed !!!\n\n");
    }

    if (answer_quotient) {
        free(answer_quotient);
        answer_quotient = NULL;
        printf("Memory Allocated For answer_quotient Successfully Freed !!!\n\n");
    }

    if (answer_product) {
        free(answer_product);
        answer_product = NULL;
        printf("Memory Allocated For answer_product Successfully Freed !!!\n\n");
    }

    if (answer_difference) {
        free(answer_difference);
        answer_difference = NULL;
        printf("Memory Allocated For answer_difference Successfully Freed !!!\n\n");
    }

    if (answer_sum) {
        free(answer_sum);
        answer_sum = NULL;
        printf("Memory Allocated For answer_sum Successfully Freed !!!\n\n");
    }

    return 0;
}

void MathematicalOperations(int x, int y, int *sum, int *difference, int *product, int *quotient, int *remainder) {
   // Performing mathematical operations
   *sum = x + y;           // Value at address sum = (x + y)
   *difference = x - y;   // Value at address difference = (x - y)
   *product = x * y;      // Value at address product = (x * y)
    
   // Ensure division by zero is handled
   if (y != 0) {
       *quotient = x / y;      // Value at address quotient = (x / y)
       *remainder = x % y;     // Value at address remainder = (x % y)
   } else {
       *quotient = 0;          // Set quotient to 0 if division by zero
       *remainder = 0;         // Set remainder to 0 if division by zero
       printf("Warning: Division by zero encountered. Quotient and Remainder set to 0.\n");
   }
}
