#include <stdio.h>

#define NUM_ROWS 5
#define NUM_COLUMNS 3

int main(void)
{
    int iArray_2D_yag[NUM_ROWS][NUM_COLUMNS];
    int iArray_1D_yag[NUM_ROWS * NUM_COLUMNS];

    int i_yag, j_yag;
    int num_yag;

    printf("Enter Elements Of Your Choice To Fill Up The Integer 2D Array\n\n");
    
    for (i_yag = 0; i_yag < NUM_ROWS; i_yag++)
    {
        printf("For ROW NUMBER %d : \n", (i_yag + 1));
        for (j_yag = 0; j_yag < NUM_COLUMNS; j_yag++)
        {
            printf("Enter Element Number %d\n", (j_yag + 1));
            scanf("%d", &num_yag);
            iArray_2D_yag[i_yag][j_yag] = num_yag;
        }
        printf("\n\n");
    }

    printf("\n\n");
    printf("Two-Dimensional ( 2D) Array Of Integers\n\n");
    
    for (i_yag = 0; i_yag < NUM_ROWS; i_yag++)
    {
        printf("****** ROW %d ******\n", (i_yag + 1));
        for (j_yag = 0; j_yag < NUM_COLUMNS; j_yag++)
        {
            printf("iArray_2D_yag[%d][%d] = %d\n", i_yag, j_yag, iArray_2D_yag[i_yag][j_yag]);
        }
        printf("\n\n");
    }

    for (i_yag = 0; i_yag < NUM_ROWS; i_yag++)
    {
        for (j_yag = 0; j_yag < NUM_COLUMNS; j_yag++)
        {
            iArray_1D_yag[(i_yag * NUM_COLUMNS) + j_yag] = iArray_2D_yag[i_yag][j_yag];
        }
    }

    printf("\n\n");
    printf("One-Dimensional ( 1D) Array Of Integers\n\n");
    
    for (i_yag = 0; i_yag < (NUM_ROWS * NUM_COLUMNS); i_yag++)
    {
        printf("iArray_1D_yag[%d] = %d\n", i_yag, iArray_1D_yag[i_yag]);
    }

    printf("\n\n");

    return(0);
}
