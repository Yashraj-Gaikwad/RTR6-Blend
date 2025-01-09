#include <stdio.h>

int main(void) {
    // Variable declarations
    int num = 5;
    int* const ptr = &num; // ptr is a constant pointer to an integer

    // Code
    printf("\n");
    printf("Current Value Of 'num' = %d\n", num);
    printf("Current 'ptr' (Address of 'num') = %p\n", (void*)ptr);

    // Modify num directly
    num++;
    printf("\nAfter num++, value of 'num' = %d\n", num);

    // Uncommenting the next line causes an error
    // ptr++; // Cannot change the address stored in a constant pointer

    // Modify value at the address pointed by ptr
    (*ptr)++;
    
    printf("\nAfter (*ptr)++, value of 'ptr' = %p\n", (void*)ptr);
    printf("Value at this 'ptr' = %d\n", *ptr);
    
    return 0;
}
