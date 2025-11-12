#include <stdio.h>

int main(void) {
    // Variable declarations
    int iArray[10];
    int i; // Corrected variable declaration

    // Code to populate the array
    for (i = 0; i < 10; i++) {
        iArray[i] = (i + 1) * 3; // Corrected assignment operator
    }

    printf("\n\n");
    printf("Elements Of The Integer Array:\n\n");
    
    // Print the elements of the array
    for (i = 0; i < 10; i++) {
        printf("iArray[%d] = %d\n", i, iArray[i]);
    }

    printf("\n\n");
    printf("Elements Of The Integer Array With Addresses:\n\n");
    
    // Print the elements and their addresses
    for (i = 0; i < 10; i++) {
        printf("iArray[%d] = %d \t Address = %p\n", i, iArray[i], (void*)&iArray[i]);
    }

    printf("\n\n");
    
    return 0;
}
