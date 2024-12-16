//

#include <stdio.h>

int main(void)
{
    // code
    printf("\n \n");
    printf("Going on to next line.. using \\n Escape Sequence \n \n");
    printf("Demonstrating  \t Horizontal \t Tab \t Using \t \\t Escape Sequence\n \n");
    printf("\"This is a double quoted output\" Done using \\\" \\\" Escape Sequence\n \n");
    printf("\'This is a single quoted output\' Done using \\\' \\\' Escape Sequence\n \n");

    printf("BACKSPACE Turned to BACKSPACE \b using Escape Sequence \\b \n \n");

    printf("\r Demonstrating Carriage Return Using \\r Escape Sequence \n");
    printf("Demonstrating \r Carriage Return Using \\r Escape Sequence \n");
    printf("Demonstrating Carriage \r Return Using \\r Escape Sequence \n\n");

    // 0x41 is hexadecimal code for letter A 
    // xhh is placeholder for x followed by 2 digits hh
    // Forming a Hexadecimal Number
    printf("Demonstrating \x41 Using \\xhh Escape Sequence \n\n");

    // 102 is the octal code for B
    // ooo is the placeholder for 3 digits forming an octal no.
    printf("Demonstrating \102 Using \\ooo Escape Sequence \n\n");

    return (0);
}

