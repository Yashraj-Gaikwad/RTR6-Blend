#include <stdio.h>
#include <stdlib.h>

#define MAX_STRING_LENGTH 512

// Function prototypes
void MyStrrev(char *str_destination, char *str_source);
int MyStrlen(char *str);

int main(void) {
    // Variable declarations
    char *chArray_Original = NULL, *chArray_Reversed = NULL; // A Character Array Is A String
    int original_string_length;

    // Code
    // *** STRING INPUT ***
    printf("\n\n");

    chArray_Original = (char *)malloc(MAX_STRING_LENGTH * sizeof(char));
    if (chArray_Original == NULL) {
        printf("MEMORY ALLOCATION FOR ORIGINAL STRING FAILED !!! EXITING NOW...\n\n");
        exit(1);
    }

    printf("Enter A String: \n\n");
    fgets(chArray_Original, MAX_STRING_LENGTH, stdin); // Using fgets instead of gets_s for safety

    // *** STRING REVERSE ***
    original_string_length = MyStrlen(chArray_Original);
    
    chArray_Reversed = (char *)malloc((original_string_length + 1) * sizeof(char)); // +1 for null terminator
    if (chArray_Reversed == NULL) {
        printf("MEMORY ALLOCATION FOR REVERSED STRING FAILED !!! EXITING NOW...\n\n");
        exit(1);
    }

    MyStrrev(chArray_Reversed, chArray_Original);

    // *** STRING OUTPUT ***
    printf("\n\n");
    printf("The Original String Entered By You (i.e : chArray_Original) Is:\n\n");
    printf("%s\n", chArray_Original);

    printf("\n\n");
    printf("The Reversed String (i.e : chArray_Reversed) Is:\n\n");
    printf("%s\n", chArray_Reversed);

    // Free allocated memory
    if (chArray_Reversed) {
        free(chArray_Reversed);
        chArray_Reversed = NULL;
        printf("\n\nMEMORY ALLOCATED TO REVERSED STRING HAS BEEN SUCCESSFULLY FREED !!!\n\n");
    }

    if (chArray_Original) {
        free(chArray_Original);
        chArray_Original = NULL;
        printf("\n\nMEMORY ALLOCATED TO ORIGINAL STRING HAS BEEN SUCCESSFULLY FREED !!!\n\n");
    }

    return 0;
}

// Function to reverse a string
void MyStrrev(char *str_destination, char *str_source) {
    // Variable declarations
    int iStringLength = 0;
    int i, j, len;

    // Code
    iStringLength = MyStrlen(str_source);
    
    len = iStringLength - 1; // Last index of the source string

    // Copy characters in reverse order
    for (i = 0, j = len; i < iStringLength; i++, j--) {
        *(str_destination + i) = *(str_source + j);
    }

    *(str_destination + i) = '\0'; // Null-terminate the destination string
}

// Function to calculate the length of a string
int MyStrlen(char *str) {
    // Variable declarations
    int j;
    int string_length = 0;

    // Code
    // *** DETERMINING EXACT LENGTH OF THE STRING BY DETECTING THE FIRST OCCURRENCE OF NULL-TERMINATING CHARACTER ('\0') ***
    for (j = 0; j < MAX_STRING_LENGTH; j++) {
        if (str[j] == '\0') {
            break;
        } else {
            string_length++;
        }
    }

    return string_length;
}
