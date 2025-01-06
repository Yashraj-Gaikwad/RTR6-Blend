#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    // functions
    void MyStrcat(char[], char[]);

    // variables
    char chArrayOne_yag[MAX_STRING_LENGTH];
    char chArrayTwo_yag[MAX_STRING_LENGTH];

    // code
    printf("\n");
    printf("Enter First String: \n");
    gets_s(chArrayOne_yag, MAX_STRING_LENGTH);

    printf("\n");
    printf("Enter Second String: \n");
    gets_s(chArrayTwo_yag, MAX_STRING_LENGTH);

    printf("\n Before Concatenation \n");
    printf("String One Entered by you is: \n");
    printf("%s \n", chArrayOne_yag);

    printf("\n");
    printf("String Two Entered by you is: \n\n");
    printf("%s \n", chArrayTwo_yag);

    MyStrcat(chArrayOne_yag, chArrayTwo_yag);

    printf("After Concatenation \n\n");
    
    printf("ch_ArrayOne[] is : \n\n");
    printf("%s \n", chArrayOne_yag);

    printf("ch_ArrayTwo[] is : \n\n");
    printf("%s ", chArrayTwo_yag);

    return 0;
}

void MyStrcat(char str_destination[], char str_source[])
{
    // funtions
    int Mystrlen(char[]);

    // variables
    int iStringLen_Source = 0;
    int iStringLen_Des = 0;
    int i,j;

    // code
    iStringLen_Source = MyStrlen(str_source);
    iStringLen_Des = MyStrlen(str_source);

    for(i = iStringLen_Des, j = 0; j < iStringLen_Source; i++, j++)
    {
        str_destination[i] = str_source[j];

    }

    str_destination[i] = '\0';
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
