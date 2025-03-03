#include <stdio.h>
#include <stdlib.h>

#define MAX_STRING_LENGTH 512

// Function to calculate the length of a string
int MyStrlen(char *str) {
    int string_length = 0;
    while (str[string_length] != '\0' && string_length < MAX_STRING_LENGTH) {
        string_length++;
    }
    return string_length;
}

// Function to copy a string
void MyStrcpy(char *str_destination, char *str_source) {
    int iStringLength = MyStrlen(str_source);
    for (int j = 0; j < iStringLength; j++) {
        *(str_destination + j) = *(str_source + j);
    }
    *(str_destination + iStringLength) = '\0'; // Ensure null-termination
}

// Function to replace vowels with hash symbols
char* ReplaceVowelsWithHashSymbol(char *s) {
    char *new_string = NULL;
    new_string = (char *)malloc((MyStrlen(s) + 1) * sizeof(char)); // +1 for null-termination
    if (new_string == NULL) {
        printf("COULD NOT ALLOCATE MEMORY FOR NEW STRING !!!\n\n");
        return NULL;
    }

    MyStrcpy(new_string, s);

    for (int i = 0; i < MyStrlen(new_string); i++) {
        switch (new_string[i]) {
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
                new_string[i] = '#';
                break;
            default:
                break;
        }
    }

    return new_string;
}

int main(void) {
    char string[MAX_STRING_LENGTH];
    char *replaced_string = NULL;

    printf("\n\n");
    printf("Enter String: ");
    gets_s(string, MAX_STRING_LENGTH);

    replaced_string = ReplaceVowelsWithHashSymbol(string);
    if (replaced_string == NULL) {
        printf("ReplaceVowelsWithHashSymbol() Function Has Failed !!! Exiting Now... \n\n");
        exit(0);
    }

    printf("\n\n");
    printf("Replaced String Is: \n\n");
    printf("%s\n\n", replaced_string);

    if (replaced_string) {
        free(replaced_string);
        replaced_string = NULL;
    }

    return 0;
}
