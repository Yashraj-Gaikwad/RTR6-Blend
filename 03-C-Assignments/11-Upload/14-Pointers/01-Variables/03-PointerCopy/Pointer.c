#include <stdio.h>

int main(void) {
    // Variable declarations
    int num;
    int *ptr = NULL;
    int *copy_ptr = NULL;

    // Code
    num = 5; // Assigning a value to num
    ptr = &num; // ptr holds the address of num

    printf("\n\n");
    printf("****** BEFORE copy_ptr = ptr ******\n");
    printf("Value of num        : %d\n", num);
    printf("Address of num      : %p\n", (void*)&num);
    printf("Value at address of num : %d\n", *(&num));
    printf("Value of ptr        : %p\n", (void*)ptr);
    printf("Value pointed to by ptr: %d\n", *ptr);

    // Copying the pointer
    copy_ptr = ptr; // Now copy_ptr points to the same location as ptr

    printf("\n\n");
    printf("****** AFTER copy_ptr = ptr ******\n");
    printf("Value of copy_ptr   : %p\n", (void*)copy_ptr);
    printf("Value pointed to by copy_ptr: %d\n", *copy_ptr);

    return 0;
}
