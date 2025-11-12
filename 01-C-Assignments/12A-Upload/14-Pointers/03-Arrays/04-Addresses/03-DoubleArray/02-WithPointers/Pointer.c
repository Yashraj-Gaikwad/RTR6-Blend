#include <stdio.h>

int main(void) {
    // Variable declarations
    double dArray[10]; // Corrected the array size
    double *ptr_dArray = NULL; // Pointer declaration
    int i;

    // Code to populate the array
    for (i = 0; i < 10; i++) { // Start from 0 to fill the entire array
        dArray[i] = (double)(i + 1) * 1.333333; // Use double instead of float
    }

    // Assigning base address of array 'dArray' to double pointer 'ptr_dArray'
    ptr_dArray = dArray; // Same as ptr_dArray = &dArray[0];

    printf("\n\n");
    printf("Elements Of The 'double' Array:\n\n");
    
    // Print the elements of the array using pointer
    for (i = 0; i < 10; i++) {
        printf("dArray[%d] = %lf\n", i, *(ptr_dArray + i)); // Use %lf for double
    }

    printf("\n\n");
    printf("Elements Of The 'double' Array With Addresses:\n\n");
    
    // Print the elements and their addresses using pointer
    for (i = 0; i < 10; i++) {
        printf("dArray[%d] = %lf \t Address = %p\n", i, *(ptr_dArray + i), (void*)(ptr_dArray + i)); // Use %lf for double
    }

    printf("\n\n");

    return 0; // Return 0 to indicate successful execution
}
