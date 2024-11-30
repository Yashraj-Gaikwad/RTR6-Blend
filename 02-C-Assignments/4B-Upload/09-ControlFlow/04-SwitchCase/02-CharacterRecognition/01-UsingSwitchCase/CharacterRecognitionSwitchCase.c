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

    switch(yag_ch)
    {
    // FALL THROUGH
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
            printf("Character \'%c\' Entered by you, is a VOWEL character from english alphabet!! \n", yag_ch);
        break;

    
        default:
            yag_ch_value = (int)yag_ch;

            // constant
            if((yag_ch_value >= CHAR_ALPHABET_UPPER_CASE_BEGINNING && yag_ch_value <= CHAR_ALPHABET_UPPER_CASE_ENDING) || (yag_ch_value >= CHAR_ALPHABET_LOWER_CASE_BEGINNING) && yag_ch_value <= CHAR_ALPHABET_LOWER_CASE_ENDING)
            {
                printf("Character \'%c\' Entered by you, is a CONSTANT character from english alphabet!! \n", yag_ch);
            }

            else if(yag_ch_value >= CHAR_DIGIT_BEGINNING && yag_ch_value <= CHAR_DIGIT_ENDING)
            {
                printf("Character \'%c\' Entered by you, is a DIGIT character from english alphabet!! \n", yag_ch);
            }

            else
            {
                printf("Character \'%c\' Entered by you, is a SPECIAL character from english alphabet!! \n", yag_ch);
            }
        break;
    }

    printf("Switch case block complete\n");

    return (0);
}

