#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    char strArray_yag[5][10];
    int char_size_yag;
    int strArray_size_yag;
    int strArray_num_elements_yag, strArray_num_rows_yag, strArray_num_columns_yag;
    int i_yag;

    printf("\n\n");

    char_size_yag = sizeof(char);

    strArray_size_yag = sizeof(strArray_yag);

    printf("Size Of Two Dimensional ( 2D) Character Array (String Array) Is  %d\n\n", strArray_size_yag);

    strArray_num_rows_yag = strArray_size_yag / sizeof(strArray_yag[0]);

    printf("Number of Rows (Strings) In Two Dimensional ( 2D) Character Array (String Array) Is= %d\n\n", strArray_num_rows_yag);

    strArray_num_columns_yag = sizeof(strArray_yag[0]) / char_size_yag;

    printf("Number of Columns In Two Dimensional ( 2D) Character Array (String Array) Is = %d\n\n", strArray_num_columns_yag);

    strArray_num_elements_yag = strArray_num_rows_yag * strArray_num_columns_yag;

    printf("Maximum Number of Elements (Characters) In Two Dimensional ( 2D) Character Array (String Array) Is = %d\n\n", strArray_num_elements_yag);

    strArray_yag[0][0] = 'M';
    strArray_yag[0][1] = 'y';
    strArray_yag[0][2] = '\0';

    strArray_yag[1][0] = 'N';
    strArray_yag[1][1] = 'a';
    strArray_yag[1][2] = 'm';
    strArray_yag[1][3] = 'e';
    strArray_yag[1][4] = '\0';

    strArray_yag[2][0] = 'I';
    strArray_yag[2][1] = 's';
    strArray_yag[2][2] = '\0';

    strArray_yag[3][0] = 'Y';
    strArray_yag[3][1] = 'a';
    strArray_yag[3][2] = 's';
    strArray_yag[3][3] = 'h';
    strArray_yag[3][4] = 'r';
    strArray_yag[3][5] = 'a';
    strArray_yag[3][6] = 'j';
    strArray_yag[3][7] = '\0';

    strArray_yag[4][0] = 'G';
    strArray_yag[4][1] = 'a';
    strArray_yag[4][2] = 'i';
    strArray_yag[4][3] = 'k';
    strArray_yag[4][4] = 'w';
    strArray_yag[4][5] = 'a';
    strArray_yag[4][6] = 'd';
    strArray_yag[4][7] = '\0';

    printf("\n\n");
    printf("The Strings In the 2D Character Array Are \n\n");

    for (i_yag = 0; i_yag < strArray_num_rows_yag; i_yag++)
        printf("%s ", strArray_yag[i_yag]);

    printf("\n\n");

    return(0);
}

int MyStrlen(char str[])
{
    int j;
    int string_length = 0;

    for (j = 0; j < MAX_STRING_LENGTH; j++)
    {
        if (str[j] == '\0')
            break;
        else
            string_length++;
    }
    return(string_length);
}
