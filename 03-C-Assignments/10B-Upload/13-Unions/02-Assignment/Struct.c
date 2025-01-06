#include <stdio.h>

union MyUnion {
    int i;
    float f;
    double d;
    char c;
};

int main(void) {
    // Variable declarations
    union MyUnion ul, u2;

    // Code
    printf("\nMembers Of Union ul Are:\n\n");

    // Assigning values to union ul
    ul.i = 6;          // Corrected assignment syntax
    ul.f = 1.2f;      // Corrected assignment syntax
    ul.d = 8.333333;  // Corrected assignment syntax
    ul.c = 'I';       // Corrected assignment syntax

    printf("ul.i = %d\n\n", ul.i);
    printf("ul.f = %f\n\n", ul.f);
    printf("ul.d = %lf\n\n", ul.d);
    printf("ul.c = %c\n\n", ul.c);

    printf("Addresses Of Members Of Union ul Are:\n\n");
    printf("ul.i = %p\n\n", (void*)&ul.i);
    printf("ul.f = %p\n\n", (void*)&ul.f);
    printf("ul.d = %p\n\n", (void*)&ul.d);
    printf("ul.c = %p\n\n", (void*)&ul.c);

    printf("MyUnion ul = %p\n\n", (void*)&ul);

    // Assigning values to union u2
    printf("\nMembers Of Union u2 Are:\n\n");
    
    u2.i = 3;
    printf("u2.i = %d\n\n", u2.i);

    u2.f = 4.5f;
    printf("u2.f = %f\n\n", u2.f);

    u2.d = 5.12764;
    printf("u2.d = %lf\n\n", u2.d);

    u2.c = 'A';
    printf("u2.c = %c\n\n", u2.c);

    printf("Addresses Of Members Of Union u2 Are:\n\n");
    printf("u2.i = %p\n\n", (void*)&u2.i);
    printf("u2.f = %p\n\n", (void*)&u2.f);
    printf("u2.d = %p\n\n", (void*)&u2.d);
    printf("u2.c = %p\n\n", (void*)&u2.c);

    printf("MyUnion u2 = %p\n\n", (void*)&u2);

    return 0;
}
