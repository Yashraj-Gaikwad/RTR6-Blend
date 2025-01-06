#include <stdio.h>

struct MyStruct {
    int i;          // Corrected data type declaration
    float f;
    double d;      // Corrected data type declaration
    char c;
};

union MyUnion {
    int i;        // Corrected data type declaration
    float f;
    double d;     // Corrected data type declaration
    char c;
};

int main(void) {
    // Variable declarations
    struct MyStruct s;
    union MyUnion u;

    // Code
    printf("\nMembers Of Struct Are:\n\n");

    // Assigning values to struct s
    s.i = 9;                // Corrected assignment syntax
    s.f = 8.7f;            // Corrected assignment syntax
    s.d = 1.233422;        // Corrected assignment syntax
    s.c = 'I';             // Corrected assignment syntax

    printf("s.i = %d\n\n", s.i);
    printf("s.f = %f\n\n", s.f);
    printf("s.d = %lf\n\n", s.d);
    printf("s.c = %c\n\n", s.c);

    printf("Addresses Of Members Of Struct Are:\n\n");
    printf("s.i = %p\n\n", (void*)&s.i);
    printf("s.f = %p\n\n", (void*)&s.f);
    printf("s.d = %p\n\n", (void*)&s.d);
    printf("s.c = %p\n\n", (void*)&s.c);

    printf("MyStruct s = %p\n\n", (void*)&s);

    printf("\nMembers Of Union Are:\n\n");

    // Assigning values to union u
    u.i = 3;
    printf("u.i = %d\n\n", u.i);

    u.f = 4.5f;           // This will overwrite u.i
    printf("u.f = %f\n\n", u.f);

    u.d = 5.12764;        // This will overwrite u.f
    printf("u.d = %lf\n\n", u.d);

    u.c = 'A';            // This will overwrite u.d
    printf("u.c = %c\n\n", u.c);

    printf("Addresses Of Members Of Union Are:\n\n");
    printf("u.i = %p\n\n", (void*)&u.i);
    printf("u.f = %p\n\n", (void*)&u.f);
    printf("u.d = %p\n\n", (void*)&u.d);
    printf("u.c = %p\n\n", (void*)&u.c);

    printf("MyUnion u = %p\n\n", (void*)&u);

    return 0;
}
