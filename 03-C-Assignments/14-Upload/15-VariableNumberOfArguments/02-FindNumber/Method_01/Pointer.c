#include <stdio.h>
#include <stdarg.h>

#define NUM_TO_BE_FOUND 3
#define NUM_ELEMENTS 10

// Function prototype
void FindNumber(int num_to_be_found, int num, ...);

int main(void)
{
    // Code to find the number
    printf("\n\n");
    
    FindNumber(NUM_TO_BE_FOUND, NUM_ELEMENTS, 3, 5, 9, 2, 3, 6, 9, 3, 1, 3);
    
    return 0;
}

// Variadic function to find occurrences of a number
void FindNumber(int num_to_be_found, int num, ...) // VARIADIC FUNCTION
{
    // Variable declarations
    int count = 0;
    int n;
    va_list numbers_list;

    // Initialize the va_list with the last known fixed parameter
    va_start(numbers_list, num);

    // Loop through the arguments
    while (num--)
    {
        n = va_arg(numbers_list, int); // Get the next argument
        if (n == num_to_be_found)      // Check if it matches the number to be found
            count++;                   // Increment count if found
    }

    // Display results
    if (count == 0)
        printf("Number %d Could Not Be Found!!!\n\n", num_to_be_found);
    else
        printf("Number %d Found %d Times!!!\n\n", num_to_be_found, count);

    va_end(numbers_list); // Clean up the va_list
}
