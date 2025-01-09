#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    // Variable declarations
    int **ptr_iArray = NULL; // Pointer-to-pointer to hold base addresses of rows
    int i, j;
    int num_rows, num_columns;

    // Accept number of rows from user
    printf("\n\n");
    printf("Enter Number Of Rows: ");
    scanf("%d", &num_rows);

    // Accept number of columns from user
    printf("\n\n");
    printf("Enter Number Of Columns: ");
    scanf("%d", &num_columns);

    // Allocating memory for the array of pointers (rows)
    printf("\n\n********** MEMORY ALLOCATION TO 2D INTEGER ARRAY **********\n\n");
    ptr_iArray = (int **)malloc(num_rows * sizeof(int *));
    
    if (ptr_iArray == NULL)
    {
        printf("FAILED TO ALLOCATE MEMORY TO %d ROWS OF 2D INTEGER ARRAY!!! EXITING NOW...\n\n", num_rows);
        exit(0);
    }
    else
    {
        printf("MEMORY ALLOCATION TO %d ROWS OF 2D INTEGER ARRAY SUCCEEDED!!!\n\n", num_rows);
    }

    // Allocating memory for each row
    for (i = 0; i < num_rows; i++)
    {
        ptr_iArray[i] = (int *)malloc(num_columns * sizeof(int)); // Allocate memory for each row
        
        if (ptr_iArray[i] == NULL) // Check if memory allocation was successful
        {
            printf("FAILED TO ALLOCATE MEMORY TO COLUMNS OF ROW %d OF 2D INTEGER ARRAY!!! EXITING NOW...\n\n", i);
            exit(0);
        }
        else
        {
            printf("MEMORY ALLOCATION TO COLUMNS OF ROW %d OF 2D INTEGER ARRAY SUCCEEDED!!!\n\n", i);
        }
    }

    // Filling up values in the array
    for (i = 0; i < num_rows; i++)
    {
        for (j = 0; j < num_columns; j++)
        {
            ptr_iArray[i][j] = (i * 1) + (j * 1); // Fill with some values
        }
    }

    // Displaying values in the array
    printf("\n\nDISPLAYING 2D ARRAY:\n\n");
    for (i = 0; i < num_rows; i++)
    {
        printf("Base Address Of Row %d: ptr_iArray[%d] = %p \t At Address: %p\n", 
               i, i, ptr_iArray[i], &ptr_iArray[i]);

        for (j = 0; j < num_columns; j++)
        {
            printf("ptr_iArray[%d][%d] = %d \t At Address: %p\n", 
                   i, j, ptr_iArray[i][j], (void*)&ptr_iArray[i][j]);
        }
        printf("\n");
    }

    // Freeing memory allocated to each row
    for (i = num_rows - 1; i >= 0; i--)
    {
        if (ptr_iArray[i])
        {
            free(ptr_iArray[i]); // Free each row's allocated memory
            ptr_iArray[i] = NULL;
            printf("MEMORY ALLOCATED TO ROW %d HAS BEEN SUCCESSFULLY FREED!!!\n\n", i);
        }
    }

    // Freeing memory allocated to the pointer array itself
    if (ptr_iArray)
    {
        free(ptr_iArray); // Free the array of pointers
        ptr_iArray = NULL;
        printf("MEMORY ALLOCATED TO ptr_iArray HAS BEEN SUCCESSFULLY FREED!!!\n\n");
    }

    return 0;
}
