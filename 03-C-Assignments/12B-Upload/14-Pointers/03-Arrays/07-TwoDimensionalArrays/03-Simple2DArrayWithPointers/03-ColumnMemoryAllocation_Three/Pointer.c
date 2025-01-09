#include <stdio.h>
#include <stdlib.h>

#define NUM_ROWS 5
#define NUM_COLUMNS 5

int main(void)
{
    // Variable declarations
    int *iArray[NUM_ROWS]; // A 2D array which will have 5 rows, number of columns varies
    int i, j;

    // Code for memory allocation
    printf("\n\n");
    printf("********** MEMORY ALLOCATION TO 2D INTEGER ARRAY **********\n\n");
    
    for (i = 0; i < NUM_ROWS; i++)
    {
        // Each row will have decreasing number of columns
        iArray[i] = (int *)malloc((NUM_COLUMNS - i) * sizeof(int));
        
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
        for (j = 0; j < (NUM_COLUMNS - i); j++)
        {
            iArray[i][j] = (i * 1) + (j * 1); // Fill the array with values
        }
    }

    // Displaying the 2D array
    printf("\n\nDISPLAYING 2D ARRAY:\n\n");
    for (i = 0; i < NUM_ROWS; i++)
    {
        for (j = 0; j < (NUM_COLUMNS - i); j++)
        {
            printf("iArray[%d][%d] = %d \t At Address: %p\n", 
                   i, j, iArray[i][j], (void*)&iArray[i][j]);
        }
        printf("\n");
    }

    // Freeing memory assigned to the 2D array (must be done in reverse order)
    for (i = NUM_ROWS - 1; i >= 0; i--)
    {
        if (iArray[i])
        {
            free(iArray[i]); // Free allocated memory for each row
            iArray[i] = NULL; // Set pointer to NULL after freeing
            printf("MEMORY ALLOCATED TO ROW %d HAS BEEN SUCCESSFULLY FREED!!!\n\n", i);
        }
    }

    return 0;
}
