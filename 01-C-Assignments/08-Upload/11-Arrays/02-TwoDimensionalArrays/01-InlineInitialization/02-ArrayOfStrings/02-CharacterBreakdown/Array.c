#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    char strArray_yag[10][15] = { "Hello!", "Welcome", "To", "Real", "Time", 
                                  "Rendering", "Batch", "(2020-21)", "Of", "ASTROMEDICOMP." };
    int iStrlengths_yag[10];
    int strArray_size_yag;
    int strArray_num_rows_yag;
    int i_yag, j_yag;

    strArray_size_yag = sizeof(strArray_yag);
    strArray_num_rows_yag = strArray_size_yag / sizeof(strArray_yag[0]);

    for (i_yag = 0; i_yag < strArray_num_rows_yag; i_yag++)
        iStrlengths_yag[i_yag] = MyStrlen_yag(strArray_yag[i_yag]);

    printf("\n\n");
    printf("The Entire String Array : \n\n");
    for (i_yag = 0; i_yag < strArray_num_rows_yag; i_yag++)
        printf("%s ", strArray_yag[i_yag]);

    printf("\n\n");
    printf("Strings In The 2D Array : \n\n");

    for (i_yag = 0; i_yag < strArray_num_rows_yag; i_yag++)
    {
        printf("String Number %d => %s\n\n", (i_yag + 1), strArray_yag[i_yag]);
        for (j_yag = 0; j_yag < iStrlengths_yag[i_yag]; j_yag++)
        {
            printf("Character %d = %c\n", (j_yag + 1), strArray_yag[i_yag][j_yag]);
        }
        printf("\n\n");
    }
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
