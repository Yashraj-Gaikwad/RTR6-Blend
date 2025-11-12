#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    // variables
    char chArray_yag[MAX_STRING_LENGTH];
    char chArray_copy_yag[MAX_STRING_LENGTH];

    // code
    printf("\n\n");
    printf("Enter A String: \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    // copy
    strcpy(chArray_copy_yag, chArray_yag);

    printf("\n\n");
    printf("String Entered by you is: \n\n");
    printf("%s \n", chArray_yag);

    printf("\n\n");
    printf("String Copied is: \n\n");
    printf("%s \n", chArray_copy_yag);

    return 0;
}

