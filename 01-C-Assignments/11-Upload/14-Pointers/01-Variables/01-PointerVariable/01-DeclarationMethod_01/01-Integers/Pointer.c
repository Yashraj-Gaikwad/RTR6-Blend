#include <stdio.h>

int main(void)
{
    // variables
    int num;
    int *ptr = NULL;

    num = 10;

    printf("\n\n");
    printf("BEFORE ptr = &num \n\n");
    printf("Value of num = %d \n\n", num);
    printf("Address of num = %p\n\n", &num);
    printf("Value at address of num = %d \n\n", *(&num));

    ptr = &num;

    printf("AFTER ptr = &num \n\n");
    printf("Value of num = %d \n\n", num);
    printf("Address of num = %p\n\n", ptr);
    printf("Value at address of num = %d \n\n", *ptr);

    return (0);
}