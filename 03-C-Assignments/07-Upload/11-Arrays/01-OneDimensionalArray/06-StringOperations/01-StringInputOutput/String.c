#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    // variables
    char chArray_yag[MAX_STRING_LENGTH];

    // code
    printf("\n\n");
    printf("Enter A String: \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    printf("\n\n");
    printf("String Entered by you is: \n\n");
    printf("%s \n", chArray_yag);

    return 0;
}

