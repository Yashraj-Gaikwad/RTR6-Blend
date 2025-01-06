#include <stdio.h>


#define MAX_STRING_LENGTH 512

int main(void)
{
    // variables
    char chArray_yag[MAX_STRING_LENGTH];
    char chArray_Reverse_yag[MAX_STRING_LENGTH];
    
    // functions
    void MyStrrev(char[], char[]);

    // code
    printf("\n\n");
    printf("Enter A String: \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    printf("\n\n");
    printf("String Entered by you is: \n\n");
    printf("%s \n", chArray_yag);

    MyStrrev(chArray_Reverse_yag, chArray_yag);

    printf("\n\n");
    printf("Reversed String is: \n\n");
    printf("%s \n", chArray_Reverse_yag);


    return 0;
}

void MyStrrev(char str_destination[], char str_source[])
{
    // funtions
    int Mystrlen(char[]);

    // variables
    int iStringLen = 0;
    int i,j,len;

    // code
    iStringLen = MyStrlen(str_source);

    len = iStringLen -1;

    for(i = 0, j = len; i < iStringLen, j >= 0; i++, j--)
    {
        str_destination[i] = str_source[j];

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
