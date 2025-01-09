#include <stdio.h>
#include <stdlib.h>

#define NUM_ROWS 5
#define NUM_COLUMNS 3

int main(void)
{
    // Variable declarations
    int iArray[NUM_ROWS][NUM_COLUMNS];
    int i, j;

    // Code to fill the array
    // Every row of a 2D array is an integer array itself comprising of 'NUM_COLUMNS' integer elements
    for (i = 0; i < NUM_ROWS; i++)
    {
        for (j = 0; j < NUM_COLUMNS; j++)
        {
            *(iArray[i] + j) = (i + 1) * (j + 1); // Treating iArray[i] as a 1D array using pointers
        }
    }

    printf("\n\n");
    printf("2D Integer Array Elements Along With Addresses:\n\n");

    for (i = 0; i < NUM_ROWS; i++)
    {
        for (j = 0; j < NUM_COLUMNS; j++)
        {
            printf("*(iArray[%d] + %d) = %d \t At Address: %p\n", 
                   i, j, *(iArray[i] + j), (void*)(iArray[i] + j));
        }
        printf("\n");
    }

    return 0;
}
