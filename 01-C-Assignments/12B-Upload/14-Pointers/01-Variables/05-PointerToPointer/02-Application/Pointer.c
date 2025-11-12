#include <stdio.h>

int main(void)
{
    // Variable declarations
    int num;
    int *ptr = NULL;
    int **pptr = NULL; // Declaration Method 1: **pptr is a variable of type 'int'

    // Code
    num = 10;

    printf("\n\n");
    printf(" ****** BEFORE ptr & num ******\n");
    printf("Value Of 'num': %d\n", num);
    printf("Address Of 'num': %p\n", (void*)&num);
    printf("Value At Address Of 'num': %d\n", *(&num));
    printf(" ******\n\n");

    // Assigning address of variable 'num' to pointer variable 'ptr'
    ptr = &num; // 'ptr' now contains the address of 'num'

    printf("\n\n");
    printf(" ****** AFTER ptr & num ******\n");
    printf("Value Of 'num': %d\n", num);
    printf("Address Of 'num': %p\n", (void*)ptr);
    printf("Value At Address Of 'num': %d\n", *ptr);
    printf(" ******\n\n");

    // Assigning address of variable 'ptr' to pointer-to-pointer variable 'pptr'
    pptr = &ptr; // 'pptr' now contains the address of 'ptr'

    printf("\n\n");
    printf(" ****** AFTER pptr = &ptr ******\n\n");
    printf("Value Of 'num': %d\n", num);
    printf("Address Of 'num' (ptr): %p\n", (void*)ptr);
    printf("Address Of 'ptr' (pptr): %p\n", (void*)pptr);
    printf("Value At Address Of 'ptr' (*pptr): %p\n", (void*)*pptr);
    printf("Value At Address Of 'num' (*ptr) (*pptr): %d\n", **pptr);

    return 0;
}
