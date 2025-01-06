#include <stdio.h>

int main(void)
{
    
    // Character Array
    char cArray01_yag[] = { 'A', 'S', 'T', 'R', 'O', 'M', 'E', 'D', 'I', 'C', 'O', 'M', 'P', '\0' };
    char cArray02_yag[9] = {'W', 'E', 'L', 'C', 'O', 'M', 'E', 'S', '\0' };
    char cArray03_yag[] = { 'Y', 'O', 'U', '\0'};
    char cArray04_yag[] = "TO";
    char cArray05_yag[] = "REAL TIME RENDERING BATCH OF 2024-26";

    char cArray06_WithoutNullTerminatior[] = {'H', 'E', 'L', 'L', 'O'};

    printf("\n\n");

    printf("Size of chArray_01: %zu \n\n", sizeof(cArray01_yag));
    printf("Size of chArray_02: %zu \n\n", sizeof(cArray02_yag));
    printf("Size of chArray_03: %zu \n\n", sizeof(cArray03_yag));
    printf("Size of chArray_04: %zu \n\n", sizeof(cArray04_yag));
    printf("Size of chArray_05: %zu \n\n", sizeof(cArray05_yag));
    
    printf("\n\n");

    printf("The Strings Are: \n\n");
    printf("chArray_01: %s \n\n", cArray01_yag);
    printf("chArray_02: %s \n\n", cArray02_yag);
    printf("chArray_03: %s \n\n", cArray03_yag);
    printf("chArray_04: %s \n\n", cArray04_yag);
    printf("chArray_05: %s \n\n", cArray05_yag);
    
    printf("\n\n");
    printf("Size of chArray_WithoutNullTerminator: %zu \n\n", sizeof(cArray06_WithoutNullTerminatior));
    printf("chArray_WithoutNullTerminator: %s \n\n", cArray06_WithoutNullTerminatior);

    return 0;
}

