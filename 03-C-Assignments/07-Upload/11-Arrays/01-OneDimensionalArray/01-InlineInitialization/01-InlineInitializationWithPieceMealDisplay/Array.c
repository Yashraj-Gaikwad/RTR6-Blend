#include <stdio.h>

int main(void)
{
    // Integer Array
    int iArray_yag[] = { 9, 30, 6, 12, 98, 95, 20, 23, 2, 45 };
    int int_size_yag;
    int iArray_size_yag;
    int iArray_num_elements_yag;

    // Float Array
    float fArray_yag[] = { 1.2f, 2.3f, 3.4f, 4.5f, 5.6f, 6.7f, 7.8f, 8.9f };
    int float_size_yag;
    int fArray_size_yag;
    int fArray_num_elements_yag;

    // Character Array
    char cArray_yag[] = { 'A', 'S', 'T', 'R', 'O', 'M', 'E', 'D', 'I', 'C', 'O', 'M', 'p' };
    int char_size_yag;
    int cArray_size_yag;
    int cArray_num_elements_yag;

    // Integer Array Processing
    printf("\n\nInteger Array Elements:\n");
    for (int i = 0; i < 10; i++) {
        printf("iArray_yag[%d] = %d\n", i, iArray_yag[i]);
    }

    int_size_yag = sizeof(int);
    iArray_size_yag = sizeof(iArray_yag);
    iArray_num_elements_yag = iArray_size_yag / int_size_yag;

    printf("\nInteger Array Details:\n");
    printf("Size of int: %d bytes\n", int_size_yag);
    printf("Number of elements: %d\n", iArray_num_elements_yag);
    printf("Total array size: %d bytes\n", iArray_size_yag);

    // Float Array Processing
    printf("\n\nFloat Array Elements:\n");
    for (int i = 0; i < 8; i++) {
        printf("fArray_yag[%d] = %f\n", i, fArray_yag[i]);
    }

    float_size_yag = sizeof(float);
    fArray_size_yag = sizeof(fArray_yag);
    fArray_num_elements_yag = fArray_size_yag / float_size_yag;

    printf("\nFloat Array Details:\n");
    printf("Size of float: %d bytes\n", float_size_yag);
    printf("Number of elements: %d\n", fArray_num_elements_yag);
    printf("Total array size: %d bytes\n", fArray_size_yag);

    // Character Array Processing
    printf("\n\nCharacter Array Elements:\n");
    for (int i = 0; i < 13; i++) {
        printf("cArray_yag[%d] = %c\n", i, cArray_yag[i]);
    }

    char_size_yag = sizeof(char);
    cArray_size_yag = sizeof(cArray_yag);
    cArray_num_elements_yag = cArray_size_yag / char_size_yag;

    printf("\nCharacter Array Details:\n");
    printf("Size of char: %d bytes\n", char_size_yag);
    printf("Number of elements: %d\n", cArray_num_elements_yag);
    printf("Total array size: %d bytes\n", cArray_size_yag);

    return 0;
}

