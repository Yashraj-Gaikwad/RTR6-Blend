#include <stdio.h>

int main(void) {
    // Variable declarations
    double dArray[10]; // Corrected the array size
    int i;

    // Code to populate the array
    for (i = 0; i < 10; i++) { // Start from 0 to fill the entire array
        dArray[i] = (double)(i + 1) * 1.333333; // Use double instead of float
    }

    printf("\n\n");
    printf("Elements Of The 'double' Array:\n\n");
    
    // Print the elements of the array
    for (i = 0; i < 10; i++) {
        printf("dArray[%d] = %lf\n", i, dArray[i]); // Use %lf for double
    }

    printf("\n\n");
    printf("Elements Of The 'double' Array With Addresses:\n\n");
    
    // Print the elements and their addresses
    for (i = 0; i < 10; i++) {
        printf("dArray[%d] = %lf \t Address = %p\n", i, dArray[i], (void*)&dArray[i]); // Use %lf for double
    }

    printf("\n\n");

    return 0; // Return 0 to indicate successful execution
}
