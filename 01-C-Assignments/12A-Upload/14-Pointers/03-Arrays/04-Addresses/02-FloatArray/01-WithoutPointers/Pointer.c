#include <stdio.h>

int main(void) {
    // Variable declarations
    float fArray[10];
    int i; // Corrected variable declaration

    // Code to populate the array
    for (i = 0; i < 10; i++) {
        fArray[i] = (float)(i + 1) * 1.5f; // Corrected assignment operator
    }

    printf("\n\n");
    printf("Elements Of The 'float' Array:\n\n");
    
    // Print the elements of the array
    for (i = 0; i < 10; i++) {
        printf("fArray[%d] = %f\n", i, fArray[i]);
    }

    printf("\n\n");
    printf("Elements Of The 'float' Array With Addresses:\n\n");
    
    // Print the elements and their addresses
    for (i = 0; i < 10; i++) {
        printf("fArray[%d] = %f \t Address = %p\n", i, fArray[i], (void*)&fArray[i]);
    }

    printf("\n\n");
    
    return 0;
}
