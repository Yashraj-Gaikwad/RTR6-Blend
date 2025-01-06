#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_STRING_LENGTH 100
#define ALPHABET_SIZE 26 // Number of letters in the English alphabet

// Structure to hold character and its count
struct CharacterCount {
    char ch;
    int ch_count;
};

// Function prototypes
void initializeCharacterCount(struct CharacterCount character_and_count[]);

int main(void) {
    struct CharacterCount character_and_count[ALPHABET_SIZE];
    initializeCharacterCount(character_and_count);

    char str[MAX_STRING_LENGTH];
    int i, j, actual_string_length = 0;

    printf("\n\n");
    printf("Enter A String: \n\n");
    fgets(str, MAX_STRING_LENGTH, stdin); // Using fgets instead of gets_s for safety

    actual_string_length = strlen(str);
    
    printf("\n\n");
    printf("The String You Have Entered Is:\n");
    printf("%s\n\n", str);

    for (i = 0; i < actual_string_length; i++) {
        str[i] = toupper(str[i]); // Convert to uppercase for comparison

        // Check if the character is an alphabet letter
        if (str[i] >= 'A' && str[i] <= 'Z') {
            for (j = 0; j < ALPHABET_SIZE; j++) {
                if (str[i] == character_and_count[j].ch) { // If character is present...
                    character_and_count[j].ch_count++; // Increment its count by 1
                    break; // Exit inner loop once found
                }
            }
        }
    }

    printf("\n\n");
    printf("The Number Of Occurrences Of All Characters From The Alphabet Are As Follows:\n\n");
    for (i = 0; i < ALPHABET_SIZE; i++) {
        if (character_and_count[i].ch_count > 0) { // Only display characters that were found
            printf("Character %c = %d\n", character_and_count[i].ch, character_and_count[i].ch_count);
        }
    }
    
    printf("\n\n");
    return 0;
}

// Function to initialize the character count array
void initializeCharacterCount(struct CharacterCount character_and_count[]) {
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        character_and_count[i].ch = 'A' + i; // Assign letters A-Z
        character_and_count[i].ch_count = 0; // Initialize counts to zero
    }
}
