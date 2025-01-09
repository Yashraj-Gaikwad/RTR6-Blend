#include <stdio.h>

int main(void) {
    // Variable declarations
    char cArray[10]; // Character array of size 10
    char *ptr_cArray = NULL; // Pointer to char
    int i;

    // Code to populate the array
    for (i = 0; i < 10; i++) { // Start from 0 to fill the entire array
        cArray[i] = (char)(i + 65); // Assign ASCII values for A-J (65-74)
    }

    // Assigning base address of array 'cArray' to char pointer 'ptr_cArray'
    ptr_cArray = cArray; // Same as ptr_cArray = &cArray[0];

    printf("\n\n");
    printf("Elements Of The Character Array:\n\n");
    
    // Print the elements of the array using pointer
    for (i = 0; i < 10; i++) {
        printf("cArray[%d] = %c\n", i, *(ptr_cArray + i)); // Dereference pointer to get character
    }

    printf("\n\n");
    printf("Elements Of The Character Array With Addresses:\n\n");
    
    // Print the elements and their addresses using pointer
    for (i = 0; i < 10; i++) {
        printf("cArray[%d] = %c \t Address = %p\n", i, *(ptr_cArray + i), (void*)(ptr_cArray + i)); // Use %p for address
    }

    printf("\n\n");

    return 0; // Return 0 to indicate successful execution
}
