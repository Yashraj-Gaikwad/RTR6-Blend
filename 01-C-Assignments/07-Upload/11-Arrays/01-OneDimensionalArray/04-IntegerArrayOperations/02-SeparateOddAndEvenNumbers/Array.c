#include <stdio.h>

#define NUM_ELEMENTS 10

int main(void)
{
    // Integer Array
    int iArray_yag[NUM_ELEMENTS];
    int i, num, sum = 0;
    
    // code
    printf("\n\n");
    printf("Enter Integer Elements for Array: \n\n");
    
    // Integer Array Processing
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        scanf("%d", &num);
        iArray_yag[i] = num;
    }

    printf("\n\n");
    printf("Even Integer Elements for Array: \n\n");
    
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        
        if((iArray_yag[i] % 2) == 0)
        {
            printf("%d \n", iArray_yag[i]);
        }
    }
    
    printf("\n\n");
    printf("Odd Integer Elements for Array: \n\n");
    
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        
        if((iArray_yag[i] % 2) != 0)
        {
            printf("%d \n", iArray_yag[i]);
        }
    }
    
    return 0;
}

