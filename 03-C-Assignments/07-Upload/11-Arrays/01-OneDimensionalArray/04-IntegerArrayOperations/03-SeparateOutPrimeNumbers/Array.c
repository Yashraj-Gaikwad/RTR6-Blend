#include <stdio.h>

#define NUM_ELEMENTS 10

int main(void)
{
    // Integer Array
    int iArray_yag[NUM_ELEMENTS];
    int num, count = 0;
    
    // code
    printf("\n\n");
    printf("Enter Integer Elements for Array: \n\n");
    
    // Integer Array Processing
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        scanf("%d", &num);
        
        if(num < 0)
            num = -1 * num;
        
        iArray_yag[i] = num;
    }

    // print array 
    // Integer Array Processing
    printf("\n Print Array \n\n");
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        printf("%d \n", iArray_yag[i]);
        
    }

    printf("\n\n");
    printf("Prime Integer Elements for Array: \n\n");
    
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        count = 0;  // Reset count for each number
        
        // Skip 0 and 1
        if (iArray_yag[i] <= 1) continue;
        
        for (int j = 2; j < iArray_yag[i]; j++) {
            if (iArray_yag[i] % j == 0) {
                count++;
                break;  // Exit loop if divisible
            }
        }
        
        // Print if no divisors found
        if (count == 0) {
            printf("%d \n", iArray_yag[i]);
        }
    }
    
    return 0;
}

