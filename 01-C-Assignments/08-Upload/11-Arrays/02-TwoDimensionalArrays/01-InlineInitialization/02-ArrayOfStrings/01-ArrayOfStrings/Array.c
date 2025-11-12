#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    char strArray_yag[10][15] = { "Hello!", "Welcome", "To", "Real", "Time", 
                                  "Rendering", "Batch", "(2020-21)", "Of", "ASTROMEDICOMP." };
    
    int char_size_yag;
    int strArray_size_yag;
    int strArray_num_elements_yag, strArray_num_rows_yag, strArray_num_columns_yag;
    int strActual_num_chars_yag = 0;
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
    printf("Maximum Number of Elements (Characters) In Two Dimensional ( 2D) Character Array (String Array) Is= %d\n\n", strArray_num_elements_yag);

    for (i_yag = 0; i_yag < strArray_num_rows_yag; i_yag++)
    {
        strActual_num_chars_yag = strActual_num_chars_yag + MyStrlen_yag(strArray_yag[i_yag]);
    }
    printf("Actual Number of Elements (Characters) In Two Dimensional ( 2D) Character Array (String Array) Is= %d\n\n", strActual_num_chars_yag);

    printf("\n\n");
    printf("Strings In The 2D Array : \n\n");

    printf("%s ", strArray_yag[0]);
    printf("%s ", strArray_yag[1]);
    printf("%s ", strArray_yag[2]);
    printf("%s ", strArray_yag[3]);
    printf("%s ", strArray_yag[4]);
    printf("%s ", strArray_yag[5]);
    printf("%s ", strArray_yag[6]);
    printf("%s ", strArray_yag[7]);
    printf("%s ", strArray_yag[8]);
    printf("%s\n\n", strArray_yag[9]);

    return(0);
}

int MyStrlen_yag(char str_yag[])
{
    int j_yag;
    int string_length_yag = 0;

    for (j_yag = 0; j_yag < MAX_STRING_LENGTH; j_yag++)
    {
        if (str_yag[j_yag] == '\0')
            break;
        else
            string_length_yag++;
    }

    return(string_length_yag);
}
