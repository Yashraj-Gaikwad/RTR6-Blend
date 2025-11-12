#include <stdio.h>

int main(void)
{
    int iArray_yag[3][5];
    int int_size_yag;
    int iArray_size_yag;
    int iArray_num_elements_yag, iArray_num_rows_yag, iArray_num_columns_yag;
    int i_yag, j_yag;

    printf("\n\n");

    int_size_yag = sizeof(int);

    iArray_size_yag = sizeof(iArray_yag);

    printf("Size Of Two Dimensional ( 2D) Integer Array Is %d\n\n", iArray_size_yag);

    iArray_num_rows_yag = iArray_size_yag / sizeof(iArray_yag[0]);

    printf("Number of Rows In Two Dimensional ( 2D) Integer Array Is %d\n\n", iArray_num_rows_yag);

    iArray_num_columns_yag = sizeof(iArray_yag[0]) / int_size_yag;

    printf("Number of Columns In Two Dimensional ( 2D) Integer Array Is %d\n\n", iArray_num_columns_yag);

    iArray_num_elements_yag = iArray_num_rows_yag * iArray_num_columns_yag;

    printf("Number of Elements In Two Dimensional ( 2D) Integer Array Is %d\n", iArray_num_elements_yag);

    printf("\n\n");
    printf("Elements In The 2D Array : \n\n");

    iArray_yag[0][0] = 21;
    iArray_yag[0][1] = 42;
    iArray_yag[0][2] = 63;
    iArray_yag[0][3] = 84;
    iArray_yag[0][4] = 105;

    iArray_yag[1][0] = 22;
    iArray_yag[1][1] = 44;
    iArray_yag[1][2] = 66;
    iArray_yag[1][3] = 88;
    iArray_yag[1][4] = 110;

    iArray_yag[2][0] = 23;
    iArray_yag[2][1] = 46;
    iArray_yag[2][2] = 69;
    iArray_yag[2][3] = 92;
    iArray_yag[2][4] = 115;

    for (i_yag = 0; i_yag < iArray_num_rows_yag; i_yag++)
    {
        printf("****** ROW %d ******\n", (i_yag + 1));
        for (j_yag = 0; j_yag < iArray_num_columns_yag; j_yag++)
        {
            printf("iArray_yag[%d][%d] = %d\n", i_yag, j_yag, iArray_yag[i_yag][j_yag]);
        }
        printf("\n\n");
    }

    return(0);
}
