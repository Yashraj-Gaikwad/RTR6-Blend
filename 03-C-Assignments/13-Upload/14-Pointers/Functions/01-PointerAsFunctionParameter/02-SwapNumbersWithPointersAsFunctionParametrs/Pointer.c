#include <stdio.h>

// Function declaration
void SwapNumbers(int *x, int *y);

int main(void)
{
    // Variable declarations
    int a;
    int b;

    // Code to get user input
    printf("\n\n");
    printf("Enter Value For 'A': ");
    scanf("%d", &a);

    printf("\n\n");
    printf("Enter Value For 'B': ");
    scanf("%d", &b);

    printf("\n\n");
    printf("****** BEFORE SWAPPING ******\n\n");
    printf("Value Of 'A': %d\n", a);
    printf("Value Of 'B': %d\n", b);

    // Call the swap function with addresses of a and b
    SwapNumbers(&a, &b); // Arguments passed by reference

    printf("\n\n");
    printf("****** AFTER SWAPPING ******\n\n");
    printf("Value Of 'A': %d\n", a);
    printf("Value Of 'B': %d\n", b);

    return 0;
}

// Function to swap values of two integers using pointers
void SwapNumbers(int *x, int *y)
{
    // Variable declarations
    int temp;

    // Code to swap the values
    printf("\n\n");
    printf("****** INSIDE SWAP FUNCTION ******\n\n");
    printf("Value Of 'X': %d\n", *x);
    printf("Value Of 'Y': %d\n", *y);

    temp = *x; // Store the value at address x in temp
    *x = *y;   // Assign the value at address y to address x
    *y = temp; // Assign the value of temp (original x) to address y

    printf("\n\n");
    printf("****** AFTER SWAPPING IN FUNCTION ******\n\n");
    printf("Value Of 'X': %d\n", *x);
    printf("Value Of 'Y': %d\n", *y);
}
