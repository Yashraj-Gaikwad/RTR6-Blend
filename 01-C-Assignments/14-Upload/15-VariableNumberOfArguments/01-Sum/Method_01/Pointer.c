#include <stdio.h>
#include <stdarg.h>

// Function prototype
int CalculateSum(int num, ...);

int main(void)
{
    // Variable declarations
    int answer;

    // Code to calculate sums
    printf("\n\n");
    
    answer = CalculateSum(5, 10, 26, 30, 40, 50);
    printf("Answer = %d\n\n", answer);
    
    answer = CalculateSum(10, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
    printf("Answer = %d\n\n", answer);
    
    answer = CalculateSum(0); // Example with no arguments
    printf("Answer = %d\n\n", answer);

    return 0;
}

// Variadic function to calculate the sum of numbers
int CalculateSum(int num, ...)
{
    // Variable declarations
    int sum_total = 0;
    int n;
    
    va_list numbers_list; // Declare a va_list variable

    // Initialize the va_list with the last known fixed parameter
    va_start(numbers_list, num);

    // Loop through the arguments
    while (num--)
    {
        n = va_arg(numbers_list, int); // Get the next argument
        sum_total += n;                // Add it to the total
    }

    va_end(numbers_list); // Clean up the va_list
    return sum_total;     // Return the total sum
}
