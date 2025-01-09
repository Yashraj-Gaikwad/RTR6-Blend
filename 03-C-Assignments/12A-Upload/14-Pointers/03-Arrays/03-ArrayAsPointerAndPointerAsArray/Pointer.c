#include <stdio.h>

int main(void) {
    // Variable declarations
    int iArray[] = { 10, 20, 30, 40, 50, 60, 70, 80, 90, 100 }; // Integer Array
    int *ptr_iArray = NULL; // Integer Pointer

    // Code
    printf("\n\n");
    printf("*** USING ARRAY NAME AS A POINTER i.e : Value Of xth Element Of iArray: *(iArray + x) AND Address Of xth Element Of iArray: (iArray + x) ***\n\n");
    printf("Integer Array Elements And Their Addresses:\n\n");

    for (int i = 0; i < sizeof(iArray) / sizeof(iArray[0]); i++) {
        printf("*(iArray + %d) = %d \t At Address (iArray + %d) = %p\n", i, *(iArray + i), i, (void*)(iArray + i));
    }

    // Assigning base address of integer array 'iArray' to integer pointer 'ptr_iArray'
    ptr_iArray = iArray; // Same as ... ptr_iArray = &iArray[0]

    printf("\n\n");
    printf("*** USING POINTER AS ARRAY NAME i.e : Value Of xth Element Of iArray: ptr_iArray[x] AND Address Of xth Element Of iArray: &ptr_iArray[x] ***\n\n");
    printf("Integer Array Elements And Their Addresses:\n\n");

    for (int i = 0; i < sizeof(iArray) / sizeof(iArray[0]); i++) {
        printf("ptr_iArray[%d] = %d \t At Address &ptr_iArray[%d] = %p\n", i, ptr_iArray[i], i, (void*)&ptr_iArray[i]);
    }

    return 0;
}
