#include <stdio.h>

int main(void) {
    // Variable declarations
    float num_yag;
    float *ptr_yag = NULL; // Declaration Method 2: 'ptr_yag' is a variable of type 'float*'

    // Code
    num_yag = 6.9f; // Assigning a float value

    printf("\n\n");
    printf(" ****** BEFORE ptr & num ******\n");
    printf("Value Of 'num_yag': %f\n", num_yag);
    printf("Address Of 'num_yag': %p\n", (void*)&num_yag);
    printf("Value At Address Of 'num_yag': %f\n", *(&num_yag));

    // Assigning address of variable 'num_yag' to pointer variable 'ptr_yag'
    ptr_yag = &num_yag;

    printf("\n\n");
    printf(" ****** AFTER ptr & num ******\n");
    printf("Value Of 'num_yag': %f\n", num_yag);
    printf("Address Of 'num_yag': %p\n", (void*)ptr_yag);
    printf("Value At Address Of 'num_yag': %f\n", *ptr_yag);

    return 0;
}
