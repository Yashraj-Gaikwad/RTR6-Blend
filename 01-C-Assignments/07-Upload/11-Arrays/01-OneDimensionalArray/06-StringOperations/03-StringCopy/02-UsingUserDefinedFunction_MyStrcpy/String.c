#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    // variables
    char chArray_yag[MAX_STRING_LENGTH];
    char chArray_copy_yag[MAX_STRING_LENGTH];

    // functions
    void MyStrcpy(char[], char[]);

    // code
    
    // input
    printf("\n\n");
    printf("Enter A String: \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    // copy
    MyStrcpy(chArray_copy_yag, chArray_yag);

    // output
    printf("\n\n");
    printf("String Entered by you is: \n\n");
    printf("%s \n", chArray_yag);

    printf("\n\n");
    printf("String Copied is: \n\n");
    printf("%s \n", chArray_copy_yag);

    return 0;
}

void MyStrcpy(char str_destination[], char str_source[])
{
    // funtions
    int Mystrlen(char[]);

    // variables
    int iStringLen = 0;
    int j;

    // code
    iStringLen = MyStrlen(str_source);

    for(j = 0; j < iStringLen; j++)
    {
        str_destination[j] = str_source[j];

    }

    str_destination[j] = '\0';
}

int MyStrlen(char str[])
{
    // variables
    int j;
    int string_len = 0;

    // code
    for(j = 0; j < MAX_STRING_LENGTH; j++)
    {
        if(str[j] == '\0')
            break;
        else
            string_len++;
    }

    return(string_len);
}
