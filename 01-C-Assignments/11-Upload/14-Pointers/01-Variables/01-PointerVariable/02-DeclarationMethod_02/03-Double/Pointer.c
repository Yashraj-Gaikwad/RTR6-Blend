#include <stdio.h>

int main(void) {
    // Variable declarations
    double num_yag;
    double *ptr_yag = NULL; // Declaration Method 2: 'ptr_yag' is a variable of type 'double*'

    // Code
    num_yag = 2.34343434; // Assigning a double value

    printf("\n\n");
    printf(" ****** BEFORE ptr & num ******\n");
    printf("Value Of 'num_yag': %lf\n", num_yag);
    printf("Address Of 'num_yag': %p\n", (void*)&num_yag);
    printf("Value At Address Of 'num_yag': %lf\n", *(&num_yag));

    // Assigning address of variable 'num_yag' to pointer variable 'ptr_yag'
    ptr_yag = &num_yag;

    printf("\n\n");
    printf(" ****** AFTER ptr & num ******\n");
    printf("Value Of 'num_yag': %lf\n", num_yag);
    printf("Address Of 'num_yag': %p\n", (void*)ptr_yag);
    printf("Value At Address Of 'num_yag': %lf\n", *ptr_yag);

    return 0;
}
