#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    // variables
    char chArray_yag[MAX_STRING_LENGTH];
    int iStringLength = 0;

    // code
    // String Input
    printf("\n\n");
    printf("Enter A String: \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    printf("\n\n");
    printf("String Entered by you is: \n\n");
    printf("%s \n", chArray_yag);

    // string length
    printf("\n\n");
    iStringLength = MyStrlen(chArray_yag);
    printf("Length of String is = %d Characters \n", iStringLength);

    return 0;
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
