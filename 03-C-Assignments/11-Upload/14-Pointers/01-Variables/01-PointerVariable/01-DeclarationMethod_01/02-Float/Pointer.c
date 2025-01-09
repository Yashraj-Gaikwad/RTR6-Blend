#include <stdio.h>

int main(void) {
    // Variable
    float num;
    float *ptr = NULL; // Declaration Method 1: '*ptr' is a variable of type float

    // Code
    num = 6.9f;

    printf("\n\n");
    printf(" ****** BEFORE ptr & num ******\n");
    printf("Value Of 'num': %f\n", num);
    printf("Address Of 'num': %p\n", (void*)&num);
    printf("Value At Address Of 'num': %f\n", *(&num));
    
    // Assigning address of variable 'num' to pointer variable 'ptr'
    // 'ptr' now contains address of 'num', hence, 'ptr' is SAME as '&num'
    ptr = &num;

    printf("\n\n");
    printf(" ****** AFTER ptr & num ******\n");
    printf("Value Of 'num': %f\n", num);
    printf("Address Of 'num': %p\n", (void*)ptr);
    printf("Value At Address Of 'num': %f\n", *ptr);

    return 0;
}
