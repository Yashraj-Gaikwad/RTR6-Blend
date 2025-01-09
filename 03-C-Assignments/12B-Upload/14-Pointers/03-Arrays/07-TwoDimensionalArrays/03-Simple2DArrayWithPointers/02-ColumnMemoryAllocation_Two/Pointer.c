#include <stdio.h>
#include <stdlib.h>

#define NUM_ROWS 5
#define NUM_COLUMNS_TWO 8 // Define the number of columns as 8

int main(void)
{
    // Variable declarations
    int *iArray[NUM_ROWS]; // Array of pointers for each row
    int i, j;

    // First memory allocation for a 2D array with NUM_COLUMNS as 3 (if needed)
    printf("\n\n");
    for (i = 0; i < NUM_ROWS; i++)
    {
        iArray[i] = (int *)malloc(NUM_COLUMNS_TWO * sizeof(int)); // Allocate memory for each row

        if (iArray[i] == NULL)
        {
            printf("FAILED TO ALLOCATE MEMORY TO ROW %d OF 2D INTEGER ARRAY!!! EXITING NOW...\n\n", i);
            exit(0);
        }
        else
        {
            printf("MEMORY ALLOCATION TO ROW %d OF 2D INTEGER ARRAY SUCCEEDED!!!\n\n", i);
        }
    }

    // Assigning values to the 2D array
    for (i = 0; i < NUM_ROWS; i++)
    {
        for (j = 0; j < NUM_COLUMNS_TWO; j++)
        {
            iArray[i][j] = (i + 1) * (j + 1); // Fill the array with values
        }
    }

    // Displaying the 2D array
    printf("\n\nDISPLAYING 2D ARRAY:\n\n");
    for (i = 0; i < NUM_ROWS; i++)
    {
        for (j = 0; j < NUM_COLUMNS_TWO; j++)
        {
            printf("iArray[%d][%d] = %d\n", i, j, iArray[i][j]);
        }
        printf("\n");
    }

    // Freeing memory assigned to the 2D array (must be done in reverse order)
    for (i = NUM_ROWS - 1; i >= 0; i--)
    {
        free(iArray[i]);
        iArray[i] = NULL;
        printf("MEMORY ALLOCATED TO ROW %d OF 2D INTEGER ARRAY HAS BEEN SUCCESSFULLY FREED!!!\n\n", i);
    }

    return 0;
}
