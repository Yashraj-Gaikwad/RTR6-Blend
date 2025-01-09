#include <stdio.h>
#include <stdarg.h>

#define NUM_TO_BE_FOUND 3
#define NUM_ELEMENTS 12

// Function prototypes
void FindNumber(int num_to_be_found, int num, ...);
int va_FindNumber(int num_to_be_found, int num, va_list list);

int main(void)
{
    // Code to find the number
    printf("\n\n");
    
    FindNumber(NUM_TO_BE_FOUND, NUM_ELEMENTS, 3, 5, 9, 2, 3, 6, 9, 3, 1, 3);
    
    return 0;
}

// Variadic function to find occurrences of a number
void FindNumber(int num_to_be_found, int num, ...)
{
    // Variable declarations
    va_list numbers_list;

    // Initialize the va_list with the last known fixed parameter
    va_start(numbers_list, num);

    // Call the helper function to find the count of the number
    int count = va_FindNumber(num_to_be_found, num, numbers_list);

    // Display results
    if (count == 0)
        printf("Number %d Could Not Be Found!!!\n\n", num_to_be_found);
    else
        printf("Number %d Found %d Times!!!\n\n", num_to_be_found, count);

    va_end(numbers_list); // Clean up the va_list
}

// Helper function to find occurrences of a number using va_list
int va_FindNumber(int num_to_be_found, int num, va_list list)
{
    // Variable declarations
    int count_of_num = 0;
    int n;

    // Loop through the arguments
    while (num--)
    {
        n = va_arg(list, int); // Get the next argument
        if (n == num_to_be_found) // Check if it matches the number to be found
            count_of_num++;      // Increment count if found
    }

    return count_of_num; // Return the count of occurrences
}
