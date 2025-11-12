#include <stdio.h>
#include <conio.h>

#define CHAR_ALPHABET_UPPER_CASE_BEGINNING 65
#define CHAR_ALPHABET_UPPER_CASE_ENDING 90

#define CHAR_ALPHABET_LOWER_CASE_BEGINNING 97
#define CHAR_ALPHABET_LOWER_CASE_ENDING 122

#define CHAR_DIGIT_BEGINNING 48
#define CHAR_DIGIT_ENDING 57

int main(void)
{
    // variable declarations
    int yag_ch_value;
    char yag_ch;

    // code
    printf("\n");
    printf("Enter Character : \n");
    yag_ch = getch();
    printf("\n");

    if ((yag_ch == 'A' || yag_ch == 'a') || (yag_ch == 'E' || yag_ch == 'e') || (yag_ch == 'I' || yag_ch == 'i') || (yag_ch == 'O' || yag_ch == 'o') || (yag_ch == 'U' || yag_ch == 'u'))
    {
        printf("Character \'%c\' Entered by you, is a VOWEL character from english alphabet!! \n", yag_ch);
    }

    else
    {

        yag_ch_value = (int)yag_ch;

        // constant
        if ((yag_ch_value >= CHAR_ALPHABET_UPPER_CASE_BEGINNING && yag_ch_value <= CHAR_ALPHABET_UPPER_CASE_ENDING) || (yag_ch_value >= CHAR_ALPHABET_LOWER_CASE_BEGINNING) && yag_ch_value <= CHAR_ALPHABET_LOWER_CASE_ENDING)
        {
            printf("Character \'%c\' Entered by you, is a CONSTANT character from english alphabet!! \n", yag_ch);
        }

        else if (yag_ch_value >= CHAR_DIGIT_BEGINNING && yag_ch_value <= CHAR_DIGIT_ENDING)
        {
            printf("Character \'%c\' Entered by you, is a DIGIT character from english alphabet!! \n", yag_ch);
        }

        else
        {
            printf("Character \'%c\' Entered by you, is a SPECIAL character from english alphabet!! \n", yag_ch);
        }
    }

    return (0);
}
