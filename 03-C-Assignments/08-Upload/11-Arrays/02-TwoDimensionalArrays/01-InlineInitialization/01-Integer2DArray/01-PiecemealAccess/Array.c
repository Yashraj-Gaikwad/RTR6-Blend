#include <stdio.h>

int main(void)
{
    int iArray_yag[5][3] = { {1, 2, 3}, {2, 4, 6}, {3, 6, 9}, {4, 8, 12}, {5, 10, 15} };
    int int_size_yag;
    int iArray_size_yag;
    int iArray_num_elements_yag, iArray_num_rows_yag, iArray_num_columns_yag;

    printf("\n\n");

    int_size_yag = sizeof(int);

    iArray_size_yag = sizeof(iArray_yag);
    printf("Size Of Two Dimensional (2D) Integer Array Is %d\n\n", iArray_size_yag);

    iArray_num_rows_yag = iArray_size_yag / sizeof(iArray_yag[0]);
    printf("Number of Rows In Two Dimensional (2D) Integer Array Is %d\n\n", iArray_num_rows_yag);

    iArray_num_columns_yag = sizeof(iArray_yag[0]) / int_size_yag;
    printf("Number of Columns In Two Dimensional (2D) Integer Array Is  %d\n\n", iArray_num_columns_yag);

    iArray_num_elements_yag = iArray_num_rows_yag * iArray_num_columns_yag;
    printf("Number of Elements In Two Dimensional (2D) Integer Array Is  %d\n\n", iArray_num_elements_yag);

    printf("\n\n");
    printf("Elements In The 2D Array : \n\n");

    printf("****** ROW 1 ******\n");
    printf("iArray_yag[0][0] %d\n", iArray_yag[0][0]);
    printf("iArray_yag[0][1] %d\n", iArray_yag[0][1]);
    printf("iArray_yag[0][2] %d\n", iArray_yag[0][2]);

    printf("\n\n");

    printf("****** ROW 2 ******\n");
    printf("iArray_yag[1][0] = %d\n", iArray_yag[1][0]);
    printf("iArray_yag[1][1] %d\n", iArray_yag[1][1]);
    printf("iArray_yag[1][2] %d\n", iArray_yag[1][2]);

    printf("\n\n");

    printf("****** ROW 3 ******\n");
    printf("iArray_yag[2][0] %d\n", iArray_yag[2][0]);
    printf("iArray_yag[2][1] %d\n", iArray_yag[2][1]);
    printf("iArray_yag[2][2] %d\n", iArray_yag[2][2]);

    printf("\n\n");

    printf("****** ROW 4 ******\n");
    printf("iArray_yag[3][0] %d\n", iArray_yag[3][0]);
    printf("iArray_yag[3][1] %d\n", iArray_yag[3][1]);
    printf("iArray_yag[3][2] %d\n", iArray_yag[3][2]);

    printf("\n\n");

    printf("****** ROW 5 ******\n");
    printf("iArray_yag[4][0] %d\n", iArray_yag[4][0]);
    printf("iArray_yag[4][1] %d\n", iArray_yag[4][1]);
    printf("iArray_yag[4][2] %d\n", iArray_yag[4][2]);

    printf("\n\n");

    return(0);
}
