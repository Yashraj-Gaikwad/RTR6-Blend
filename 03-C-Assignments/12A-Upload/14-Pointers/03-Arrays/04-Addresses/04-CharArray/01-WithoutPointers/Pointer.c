#include <stdio.h>

int main(void) {
    // Variable declarations
    char cArray[10]; // Character array of size 10
    int i; // Corrected variable declaration

    // Code to populate the array
    for (i = 0; i < 10; i++) { // Start from 0 to fill the entire array
        cArray[i] = (char)(i + 65); // Assign ASCII values for A-J (65-74)
    }

    printf("\n\n");
    printf("Elements Of The Character Array:\n\n");
    
    // Print the elements of the array
    for (i = 0; i < 10; i++) {
        printf("cArray[%d] = %c\n", i, cArray[i]);
    }

    printf("\n\n");
    printf("Elements Of The Character Array With Addresses:\n\n");
    
    // Print the elements and their addresses
    for (i = 0; i < 10; i++) {
        printf("cArray[%d] = %c \t Address = %p\n", i, cArray[i], (void*)&cArray[i]);
    }

    printf("\n\n");

    return 0; // Return 0 to indicate successful execution
}
