#include <stdio.h>
#include <stdlib.h>

#define NUM_ROWS 5
#define NUM_COLUMNS 3

int main(void)
{
    // Variable declarations
    int *iArray[NUM_ROWS]; // A 2D array which will have 5 rows and number of columns can be decided later on
    int i, j;

    // Code to allocate memory for each row
    printf("\n\n");
    for (i = 0; i < NUM_ROWS; i++)
    {
        iArray[i] = (int *)malloc(NUM_COLUMNS * sizeof(int)); // Allocate memory for each row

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
        for (j = 0; j < NUM_COLUMNS; j++)
        {
            iArray[i][j] = (i + 1) * (j + 1);
        }
    }

    // Displaying the 2D array
    printf("\n\nDISPLAYING 2D ARRAY:\n\n");
    for (i = 0; i < NUM_ROWS; i++)
    {
        for (j = 0; j < NUM_COLUMNS; j++)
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
