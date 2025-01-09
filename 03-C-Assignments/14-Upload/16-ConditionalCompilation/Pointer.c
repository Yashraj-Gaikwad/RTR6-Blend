#include <stdio.h>

#define MY_PI_VERSION 3 // Change value and see the output.

#ifdef MY_PI_VERSION

#if MY_PI_VERSION <= 1
    #define MY_PI 3.0
#elif MY_PI_VERSION == 2
    #define MY_PI 3.14
#elif MY_PI_VERSION == 3
    #define MY_PI 3.141592
#elif MY_PI_VERSION == 4
    #define MY_PI 3.14159265
#elif MY_PI_VERSION == 5
    #define MY_PI 3.1415926535
#elif MY_PI_VERSION == 6
    #define MY_PI 3.141592653589
#elif MY_PI_VERSION == 7
    #define MY_PI 3.141592653589793
#else
    #define MY_PI 3.0 // Default value if none match
#endif // for #if

#endif // for #ifdef

#ifndef MY_PI_VERSION
    #define MY_PI 3.0 // Default value if MY_PI_VERSION is not defined
#endif

int main(void)
{
    printf("PI Version Selected = %d\n", MY_PI_VERSION);
    printf("PI Value = %.15f\n", MY_PI);

    // Additional code can go here if needed.
    printf("\n\n");
    printf("Hello World !!!\n");
    printf("\n\n");

    return 0;
}
