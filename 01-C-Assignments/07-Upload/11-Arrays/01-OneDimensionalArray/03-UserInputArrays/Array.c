#include <stdio.h>
#include <stdlib.h>

// Macros
#define INT_ARRAY_NUM_ELEMENTS 5
#define FLOAT_ARRAY_NUM_ELEMENTS 3
#define CHAR_ARRAY_NUM_ELEMENTS 15

int main(void)
{
    // Variable declarations
    int iArray_yag[INT_ARRAY_NUM_ELEMENTS];
    float fArray_yag[FLOAT_ARRAY_NUM_ELEMENTS];
    char cArray_yag[CHAR_ARRAY_NUM_ELEMENTS];
    
    // Integer Array Processing
    printf("\n\nInteger Array Elements:\n");
    for (int i = 0; i < INT_ARRAY_NUM_ELEMENTS; i++) {
        printf("Enter iArray_yag[%d]: ", i);
        scanf("%d", &iArray_yag[i]);
    }

    // Float Array Processing
    printf("\n\nFloat Array Elements:\n");
    for (int i = 0; i < FLOAT_ARRAY_NUM_ELEMENTS; i++) {
        printf("Enter fArray_yag[%d]: ", i);
        scanf("%f", &fArray_yag[i]);
    }

    // Character Array Processing
    printf("\n\nCharacter Array Elements:\n");
    getchar(); // Clear input buffer
    for (int i = 0; i < CHAR_ARRAY_NUM_ELEMENTS; i++) {
        printf("Enter cArray_yag[%d]: ", i);
        cArray_yag[i] = getchar();
        getchar(); // Consume newline
    }

    // Array Elements Output
    printf("\n\nInteger Array Elements:\n");
    for (int i = 0; i < INT_ARRAY_NUM_ELEMENTS; i++) {
        printf("iArray_yag[%d] = %d\n", i, iArray_yag[i]);
    }

    printf("\n\nFloat Array Elements:\n");
    for (int i = 0; i < FLOAT_ARRAY_NUM_ELEMENTS; i++) {
        printf("fArray_yag[%d] = %.2f\n", i, fArray_yag[i]);
    }

    printf("\n\nCharacter Array Elements:\n");
    for (int i = 0; i < CHAR_ARRAY_NUM_ELEMENTS; i++) {
        printf("cArray_yag[%d] = %c\n", i, cArray_yag[i]);
    }

    return 0;
}
