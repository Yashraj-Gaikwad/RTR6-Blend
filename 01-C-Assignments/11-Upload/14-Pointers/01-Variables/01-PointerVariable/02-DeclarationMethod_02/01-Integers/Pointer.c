#include <stdio.h>

int main(void) {
    // Variable declarations
    int num_yag;
    int *ptr_yag = NULL; // Declaration Method 2: 'ptr_yag' is a variable of type 'int*'

    // Code
    num_yag = 10; // Assigning an integer value

    printf("\n\n");
    printf(" ****** BEFORE ptr & num ******\n");
    printf("Value Of 'num_yag': %d\n", num_yag);
    printf("Address Of 'num_yag': %p\n", (void*)&num_yag);
    printf("Value At Address Of 'num_yag': %d\n", *(&num_yag));

    // Assigning address of variable 'num_yag' to pointer variable 'ptr_yag'
    ptr_yag = &num_yag;

    printf("\n\n");
    printf(" ****** AFTER ptr & num ******\n");
    printf("Value Of 'num_yag': %d\n", num_yag);
    printf("Address Of 'num_yag': %p\n", (void*)ptr_yag);
    printf("Value At Address Of 'num_yag': %d\n", *ptr_yag);

    return 0;
}
