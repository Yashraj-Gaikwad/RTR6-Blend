#include <stdio.h>
#include <stdlib.h>

// Function declaration
void MultiplyArrayElementsByNumber(int *arr, int iNumElements, int n);

int main(void) {
    // Variable declaration
    int *iArray = NULL;
    int num_elements;
    int i, num;

    // Code
    printf("\n\n");
    printf("Enter How Many Elements You Want In The Integer Array: ");
    scanf("%d", &num_elements);

    iArray = (int *)malloc(num_elements * sizeof(int));
    if (iArray == NULL) {
        printf("MEMORY ALLOCATION TO ‘iArray' HAS FAILED !!! EXITING NOW...\n\n");
        exit(1);
    }

    printf("\n\n");
    printf("Enter %d Elements For The Integer Array: \n\n", num_elements);
    for (i = 0; i < num_elements; i++) {
        scanf("%d", &iArray[i]);
    }

    // *** DISPLAY ARRAY ELEMENTS BEFORE PASSING TO THE FUNCTION ***
    printf("\n\n");
    printf("Array Before Passing To Function MultiplyArrayElementsByNumber(): \n\n");
    for (i = 0; i < num_elements; i++) {
        printf("iArray[%d] = %d\n", i, iArray[i]);
    }

    printf("\n\n");
    printf("Enter The Number By Which You Want To Multiply Each Array Element: ");
    scanf("%d", &num);

    MultiplyArrayElementsByNumber(iArray, num_elements, num);

    // *** DISPLAY ARRAY ELEMENTS AFTER FUNCTION CALL ***
    printf("\n\n");
    printf("Array Returned By Function MultiplyArrayElementsByNumber(): \n\n");
    for (i = 0; i < num_elements; i++) {
        printf("iArray[%d] = %d\n", i, iArray[i]);
    }

    // Free allocated memory
    if (iArray) {
        free(iArray);
        iArray = NULL;
        printf("\n\nMEMORY ALLOCATED TO ‘iArray' HAS BEEN SUCCESSFULLY FREED !!!\n\n");
    }

    return 0;
}

// Function to multiply array elements by a number
void MultiplyArrayElementsByNumber(int *arr, int iNumElements, int n) {
    // Variable declarations
    int i;

    // Code
    for (i = 0; i < iNumElements; i++) {
        arr[i] = arr[i] * n;
    }
}
