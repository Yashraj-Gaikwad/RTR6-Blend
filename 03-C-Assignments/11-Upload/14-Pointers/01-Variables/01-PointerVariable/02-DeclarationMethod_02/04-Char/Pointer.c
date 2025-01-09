#include <stdio.h>

int main(void) {
    // Variable declarations
    char ch_yag;
    char *ptr_yag = NULL; // Declaration Method 2: 'ptr_yag' is a variable of type 'char*'

    // Code
    ch_yag = 'A'; // Assigning a character

    printf("\n\n");
    printf(" ****** BEFORE ptr & ch ******\n");
    printf("Value Of 'ch_yag': %c\n", ch_yag);
    printf("Address Of 'ch_yag': %p\n", (void*)&ch_yag);
    printf("Value At Address Of 'ch_yag': %c\n", *(&ch_yag));

    // Assigning address of variable 'ch_yag' to pointer variable 'ptr_yag'
    ptr_yag = &ch_yag;

    printf("\n\n");
    printf(" ****** AFTER ptr & ch ******\n");
    printf("Value Of 'ch_yag': %c\n", ch_yag);
    printf("Address Of 'ch_yag': %p\n", (void*)ptr_yag);
    printf("Value At Address Of 'ch_yag': %c\n", *ptr_yag);

    return 0;
}
