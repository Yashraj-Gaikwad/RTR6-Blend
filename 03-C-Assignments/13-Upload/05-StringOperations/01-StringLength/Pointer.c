#include <stdio.h>
#include <stdlib.h>

#define MAX_STRING_LENGTH 512

// Function prototype
int MyStrlen(char *);

int main(void) {
    // Variable declarations
    char *chArray = NULL; // Character array represented by a char pointer
    int iStringLength = 0;

    // Code
    printf("\n\n");
    chArray = (char *)malloc(MAX_STRING_LENGTH * sizeof(char));
    if (chArray == NULL) {
        printf("MEMORY ALLOCATION TO CHARACTER ARRAY FAILED !!! EXITING NOW...\n\n");
        exit(1);
    }

    // *** STRING INPUT ***
    printf("Enter A String: \n\n");
    fgets(chArray, MAX_STRING_LENGTH, stdin); // Using fgets instead of gets_s for safety

    // *** STRING OUTPUT ***
    printf("\n\n");
    printf("String Entered By You Is: \n\n");
    printf("%s\n", chArray);

    // *** STRING LENGTH ***
    printf("\n\n");
    iStringLength = MyStrlen(chArray);
    printf("Length Of String Is = %d Characters !!!\n\n", iStringLength);

    // Free allocated memory
    if (chArray) {
        free(chArray);
        chArray = NULL;
    }

    return 0;
}

int MyStrlen(char *str) {
    // Variable declarations
    int j;
    int string_length = 0;

    // Code
    // *** DETERMINING EXACT LENGTH OF THE STRING, BY DETECTING THE FIRST OCCURRENCE OF NULL-TERMINATING CHARACTER ('\0') ***
    for (j = 0; j < MAX_STRING_LENGTH; j++) {
        if (*(str + j) == '\0') {
            break;
        } else {
            string_length++;
        }
    }

    return string_length;
}
