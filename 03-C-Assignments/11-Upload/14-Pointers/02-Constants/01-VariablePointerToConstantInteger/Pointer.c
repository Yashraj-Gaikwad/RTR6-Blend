#include <stdio.h>

int main(void) {
    // Variable declarations
    int num = 5;
    const int* ptr = NULL; // Pointer to a constant integer

    // Code
    ptr = &num; // Assign address of num to ptr
    printf("\n");
    printf("Current Value Of 'num' = %d\n", num);
    printf("Current 'ptr' (Address of 'num') = %p\n", (void*)ptr);
    
    // Modify num directly
    num++;
    printf("\nAfter num++, value of 'num' = %d\n", num);

    // Uncommenting the next line causes an error
    // (*ptr)++; // Cannot modify value via pointer to constant

    // Incrementing the pointer itself is allowed
    ptr++; // Move pointer to next address

    printf("\nAfter ptr++, value of 'ptr' = %p\n", (void*)ptr);
    
    return 0;
}
