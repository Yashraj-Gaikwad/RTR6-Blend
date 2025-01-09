#include <stdio.h>

struct Employee {
    char name[100];
    int age;
    float salary;
    char sex;
    char marital_status;
};

int main(void) {
    // Code
    printf("\n\n");
    printf("SIZES OF DATA TYPES AND POINTERS TO THOSE RESPECTIVE DATA TYPES ARE\n\n");
    
    printf("Size of (int)                  : %zu \t Size of pointer to int (int*)              : %zu\n\n", sizeof(int), sizeof(int*));
    printf("Size of (float)                : %zu \t Size of pointer to float (float*)            : %zu\n\n", sizeof(float), sizeof(float*));
    printf("Size of (double)               : %zu \t Size of pointer to double (double*)          : %zu\n\n", sizeof(double), sizeof(double*));
    printf("Size of (char)                 : %zu \t Size of pointer to char (char*)              : %zu\n\n", sizeof(char), sizeof(char*));
    printf("Size of (struct Employee)      : %zu \t Size of pointer to struct Employee (struct Employee*) : %zu\n\n", sizeof(struct Employee), sizeof(struct Employee*));

    return 0;
}
