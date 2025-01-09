#include <stdio.h>

int main(void) {
    // Variable declarations
    int iArray[] = { 12, 24, 36, 48, 60, 72, 84, 96, 108, 120 };
    float fArray[] = { 9.8f, 8.7f, 7.6f, 6.5f, 5.4f };
    double dArray[] = { 1.222222, 2.333333, 3.444444 }; // Changed curly braces to equals sign
    char cArray[] = { 'A', 'S', 'T', 'R', 'O', 'M', 'E', 'D', 'I', 'C', 'O', 'M', 'P', '\0' };

    // Code
    printf("\n\n");
    printf("Integer Array\n\n");
    printf("Elements And The Addresses They Occupy Are As Follows:\n");

    for (int i = 0; i < sizeof(iArray) / sizeof(iArray[0]); i++) {
        printf("iArray[%d] = %d\tAt Address %p\n", i, *(iArray + i), (iArray + i));
    }

    printf("\n\n");
    printf("Float Array\n");
    printf("Elements And The Addresses They Occupy Are As Follows:\n");

    for (int i = 0; i < sizeof(fArray) / sizeof(fArray[0]); i++) {
        printf("fArray[%d] = %f\tAt Address %p\n", i, *(fArray + i), (fArray + i));
    }

    printf("\n\n");
    printf("Double Array\n");
    printf("Elements And The Addresses They Occupy Are As Follows:\n");

    for (int i = 0; i < sizeof(dArray) / sizeof(dArray[0]); i++) {
        printf("dArray[%d] = %lf\tAt Address %p\n", i, *(dArray + i), (dArray + i));
    }

    printf("\n\n");
    printf("Character Array\n");
    printf("Elements And The Addresses They Occupy Are As Follows:\n");

    for (int i = 0; i < sizeof(cArray) / sizeof(cArray[0]); i++) {
        printf("cArray[%d] = %c\tAt Address %p\n", i, *(cArray + i), (cArray + i));
    }

    return 0;
}
