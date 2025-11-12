#include <stdio.h>

enum
{
    NEGATIVE = -1,
    ZERO,
    POSITIVE
};

// Function declaration
int Difference(int x, int y, int *diff);

int main(void)
{
    // Variable declarations
    int a, b;
    int answer, ret;

    // Code to get user input
    printf("\n\n");
    printf("Enter Value Of 'A': ");
    scanf("%d", &a);

    printf("\n\n");
    printf("Enter Value Of 'B': ");
    scanf("%d", &b);

    // Call the Difference function
    ret = Difference(a, b, &answer);

    // Display the results
    printf("\n\nDifference Of %d And %d = %d\n\n", a, b, answer);
    
    if (ret == POSITIVE)
        printf("The Difference Of %d And %d Is Positive!!!\n\n", a, b);
    else if (ret == NEGATIVE)
        printf("The Difference Of %d And %d Is Negative!!!\n\n", a, b);
    else
        printf("The Difference Of %d And %d Is Zero!!!\n\n", a, b);

    return 0;
}

int Difference(int x, int y, int *diff)
{
    // Calculate the difference
    *diff = x - y;

    // Determine the status of the difference
    if (*diff > 0)
        return POSITIVE;
    else if (*diff < 0)
        return NEGATIVE;
    else
        return ZERO;
}
