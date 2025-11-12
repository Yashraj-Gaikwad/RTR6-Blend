#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    // function
    void MyStrcpy(char[], char[]);

    char strArray_yag[5][10];
    int char_size_yag;
    int strArray_size_yag;
    int strArray_num_elements_yag, strArray_num_rows_yag, strArray_num_columns_yag;
    int i_yag;

    printf("\n\n");

    char_size_yag = sizeof(char);

    strArray_size_yag = sizeof(strArray_yag);

    printf("Size Of Two Dimensional ( 2D) Character Array (String Array) Is %d\n\n", strArray_size_yag);

    strArray_num_rows_yag = strArray_size_yag / sizeof(strArray_yag[0]);

    printf("Number of Rows (Strings) In Two Dimensional ( 2D) Character Array (String Array) Is= %d\n\n", strArray_num_rows_yag);

    strArray_num_columns_yag = sizeof(strArray_yag[0]) / char_size_yag;

    printf("Number of Columns In Two Dimensional ( 2D) Character Array (String Array) Is= %d\n\n", strArray_num_columns_yag);

    strArray_num_elements_yag = strArray_num_rows_yag * strArray_num_columns_yag;

    printf("Maximum Number of Elements (Characters) In Two Dimensional ( 2D) Character Array (String Array) Is= %d\n\n", strArray_num_elements_yag);

    MyStrcpy(strArray_yag[0], "My");
    MyStrcpy(strArray_yag[1], "Name");
    MyStrcpy(strArray_yag[2], "Is");
    MyStrcpy(strArray_yag[3], "Yashraj");
    MyStrcpy(strArray_yag[4], "Gaikwad");

    printf("\n\n");
    printf("The Strings In the 2D Character Array Are\n\n");

    for (i_yag = 0; i_yag < strArray_num_rows_yag; i_yag++)
        printf("%s ", strArray_yag[i_yag]);

    printf("\n\n");

    return(0);
}

void MyStrcpy(char str_destination[], char str_source[])
{
    int iStringLength = 0;
    int j;

    iStringLength = MyStrlen(str_source);
    for (j = 0; j < iStringLength; j++)
        str_destination[j] = str_source[j];

    str_destination[j] = '\0';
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
