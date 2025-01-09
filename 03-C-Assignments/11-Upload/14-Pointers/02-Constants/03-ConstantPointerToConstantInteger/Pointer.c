#include <stdio.h>

int main(void) {
    // Variable declarations
    int num = 5;
    const int* const ptr = &num; // ptr is a constant pointer to a constant integer

    // Code
    printf("\n");
    printf("Current Value Of 'num' = %d\n", num);
    printf("Current 'ptr' (Address of 'num') = %p\n", (void*)ptr);

    // Modify num directly
    num++;
    printf("\nAfter num++, value of 'num' = %d\n", num);

    // The following line gives an error if uncommented
    // Cannot change address stored in a constant pointer
    // ptr++;

    // The following line gives an error if uncommented
    // Cannot modify value at address pointed by a constant pointer
    // (*ptr)++;

    return 0;
}
