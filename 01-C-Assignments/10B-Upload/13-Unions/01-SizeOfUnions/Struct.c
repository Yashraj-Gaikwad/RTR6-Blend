#include <stdio.h>

struct MyStruct_yag {
    int i_yag;
    float f_yag;
    double d_yag;
    char c_yag;
};

union MyUnion_yag {
    int i_yag;
    float f_yag;
    double d_yag;
    char c_yag;
};

int main(void) {
    // Variable declarations
    struct MyStruct_yag s_yag;
    union MyUnion_yag u_yag;

    // Output sizes using %zu for size_t
    printf("\nSize Of MyStruct = %zu\n", sizeof(s_yag));
    printf("Size Of MyUnion = %zu\n", sizeof(u_yag));

    return 0;
}
