#include <stdio.h>
#include <string.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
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

    strcat(chArrayOne_yag, chArrayTwo_yag);

    printf("After Concatenation \n\n");
    
    printf("ch_ArrayOne[] is : \n\n");
    printf("%s ", chArrayOne_yag);

    printf("ch_ArrayTwo[] is : \n\n");
    printf("%s ", chArrayTwo_yag);

    return 0;
}

