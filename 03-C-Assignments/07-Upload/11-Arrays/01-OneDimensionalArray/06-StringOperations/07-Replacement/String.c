#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    //function prototype
    int MyStrlen_yag(char[]);
    void MyStrcpy_yag(char[], char[]);

    //variable declarations
    char chArray_Original_yag[MAX_STRING_LENGTH], chArray_VowelsReplaced_yag[MAX_STRING_LENGTH]; // a character array is a string
    int iStringLength_yag;
    int i_yag;

    //code

    //***string input***
    printf("\n\n");
    printf("Enter A String : \n\n");
    gets_s(chArray_Original_yag, MAX_STRING_LENGTH);

    //***string output***
    MyStrcpy_yag(chArray_VowelsReplaced_yag, chArray_Original_yag);

    iStringLength_yag = MyStrlen_yag(chArray_VowelsReplaced_yag);

    for (i_yag = 0; i_yag < iStringLength_yag; i_yag++)
    {
        switch (chArray_VowelsReplaced_yag[i_yag])
        {
        case 'A':
        case 'a':
        case 'E':
        case 'e':
        case 'I':
        case 'i':
        case 'O':
        case 'o':
        case 'U':
        case 'u':
            chArray_VowelsReplaced_yag[i_yag] = '*';
            break;
        default:
            break;
        }
    }

    //***string output***
    printf("\n\n");
    printf("String Entered By You Is : \n\n");
    printf("%s\n", chArray_Original_yag);

    printf("\n\n");
    printf("String After Replacement Of Vowels By* Is  \n\n");
    printf("%s\n", chArray_VowelsReplaced_yag);

    return(0);
}

int MyStrlen_yag(char str_yag[])
{
    //variable declarations
    int j_yag;
    int string_length_yag = 0;

    //code
    //***determining exact length of the string, by detecting the first occurence of null-terminating character ( \0) ***
    for (j_yag = 0; j_yag < MAX_STRING_LENGTH; j_yag++)
    {
        if (str_yag[j_yag] == '\0')
            break;
        else
            string_length_yag++;
    }
    return(string_length_yag);
}

void MyStrcpy_yag(char str_destination_yag[], char str_source_yag[])
{
    //function prototype
    int MyStrlen_yag(char[]);

    //variable declarations
    int iStringLength_yag = 0;
    int j_yag;

    //code
    iStringLength_yag = MyStrlen_yag(str_source_yag);
    for (j_yag = 0; j_yag < iStringLength_yag; j_yag++)
        str_destination_yag[j_yag] = str_source_yag[j_yag]; 

    str_destination_yag[j_yag] = '\0';
}
