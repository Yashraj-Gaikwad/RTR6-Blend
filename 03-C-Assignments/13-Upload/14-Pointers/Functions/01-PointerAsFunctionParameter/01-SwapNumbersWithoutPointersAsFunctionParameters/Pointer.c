#include <stdio.h>

// Function declaration
void SwapNumbers(int, int);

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
    printf("Value Of 'A': %d\n\n", a);
    printf("Value Of 'B': %d\n\n", b);

    SwapNumbers(a, b); // Arguments passed 'by value'

    printf("\n\n");
    printf("****** AFTER SWAPPING ******\n\n");
    printf("Value Of 'A': %d\n\n", a);
    printf("Value Of 'B': %d\n\n", b);

    return 0;
}

void SwapNumbers(int x, int y) // Values of 'a' and 'b' are copied into 'x' and 'y'
{
    // Variable declarations
    int temp;

    // Code to swap the values
    printf("\n\n");
    printf("****** INSIDE SWAP FUNCTION ******\n\n");
    printf("Value Of 'X': %d\n\n", x);
    printf("Value Of 'Y': %d\n\n", y);

    temp = x; // Store the value of x in temp
    x = y; // Assign the value of y to x
    y = temp; // Assign the value of temp (original x) to y

    printf("\n\n");
    printf("****** AFTER SWAPPING IN FUNCTION ******\n\n");
    printf("Value Of 'X': %d\n\n", x);
    printf("Value Of 'Y': %d\n\n", y);
}
