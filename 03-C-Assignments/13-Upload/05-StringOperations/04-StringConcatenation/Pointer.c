#include <stdio.h>
#include <stdlib.h>

#define MAX_STRING_LENGTH 512

// Function prototypes
void MyStrcat(char *str_destination, char *str_source);
int MyStrlen(char *str);

int main(void) {
    // Variable declarations
    char *chArray_One = NULL, *chArray_Two = NULL; // Character arrays to hold strings

    // Code
    // *** STRING INPUT ***
    printf("\n\n");

    chArray_One = (char *)malloc(MAX_STRING_LENGTH * sizeof(char));
    if (chArray_One == NULL) {
        printf("MEMORY ALLOCATION TO FIRST STRING FAILED !!! EXITING NOW...\n\n");
        exit(9);
    }

    printf("Enter First String: \n\n");
    fgets(chArray_One, MAX_STRING_LENGTH, stdin); // Using fgets instead of gets_s for safety

    printf("\n\n");
    chArray_Two = (char *)malloc(MAX_STRING_LENGTH * sizeof(char));
    if (chArray_Two == NULL) {
        printf("MEMORY ALLOCATION TO SECOND STRING FAILED !!! EXITING NOW...\n\n");
        exit(9);
    }

    printf("Enter Second String: \n\n");
    fgets(chArray_Two, MAX_STRING_LENGTH, stdin); // Using fgets instead of gets_s for safety

    // *** STRING CONCATENATION ***
    printf("\n\n");
    printf("****** BEFORE CONCATENATION ******\n\n");
    
    printf("The Original First String Entered By You (i.e : chArray_One) Is:\n\n");
    printf("%s\n", chArray_One);

    printf("\n\n");
    
    printf("The Original Second String Entered By You (i.e : chArray_Two) Is:\n\n");
    printf("%s\n", chArray_Two);

    MyStrcat(chArray_One, chArray_Two); // Concatenate second string to first

    // *** STRING OUTPUT ***
    printf("\n\n");
    printf("****** AFTER CONCATENATION ******\n\n");
    
    printf("chArray_One Is:\n\n");
    printf("%s\n", chArray_One);

    printf("\n\n");
    
    printf("chArray_Two Is:\n\n");
    printf("%s\n", chArray_Two);

    // Free allocated memory
    if (chArray_Two) {
        free(chArray_Two);
        chArray_Two = NULL;
        printf("\n\nMEMORY ALLOCATED TO SECOND STRING HAS BEEN SUCCESSFULLY FREED !!!\n\n");
    }

    if (chArray_One) {
        free(chArray_One);
        chArray_One = NULL;
        printf("\n\nMEMORY ALLOCATED TO FIRST STRING HAS BEEN SUCCESSFULLY FREED !!!\n\n");
    }

    return 0;
}

// Function to concatenate two strings
void MyStrcat(char *str_destination, char *str_source) {
    // Variable declarations
    int iStringLength_Source = 0, iStringLength_Destination = 0;
    
    // Get lengths of both strings
    iStringLength_Source = MyStrlen(str_source);
    iStringLength_Destination = MyStrlen(str_destination);

   // Concatenate source string to the end of destination string
   for (int i = iStringLength_Destination, j = 0; j < iStringLength_Source; i++, j++) {
       *(str_destination + i) = *(str_source + j);
   }

   *(str_destination + iStringLength_Destination + iStringLength_Source) = '\0'; // Null-terminate the destination string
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
