#include <stdio.h>
#include <string.h>  // for toupper()

int main(void)
{
    // Variable declarations
    char ch_yag, ch_i_yag;
    unsigned int ascii_ch_yag = 0;

    // Code
    printf("\n\n");
    printf("Enter The First Character Of First Name: ");
    
    // Use getchar() instead of getch() for standard C
    ch_yag = getch();

    // Convert to uppercase
    ch_yag = toupper(ch_yag);

    // Loop to find character in alphabet
    for (ch_i_yag = 'A'; ch_i_yag <= 'Z'; ch_i_yag++)
    {
        if (ch_yag == ch_i_yag)
        {
            ascii_ch_yag = (unsigned int)ch_yag;
            goto result_output_yag;  // Goto label
        }
    }

    printf("\n\n");
    printf("Goto statement not executed, so printing \"Hello, world !!!\"\n");

result_output_yag:  // Label with _yag suffix
    printf("\n\n");

    if (ascii_ch_yag == 0)
    {
        printf("You must have a strange name! Could not find the character '%c' in the entire English Alphabet!\n", ch_yag);
    }
    else
    {
        printf("Character '%c' found. It has ASCII value %u.\n", ch_yag, ascii_ch_yag);
    }

    printf("\n\n");
    return 0;
}
