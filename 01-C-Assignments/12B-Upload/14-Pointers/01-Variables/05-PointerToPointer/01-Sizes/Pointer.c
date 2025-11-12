#include <stdio.h>

struct Employee
{
    char name[100];
    int age;
    float salary;
    char sex;
    char marital_status;
};

int main(void)
{
    printf("\n\n");
    printf("SIZES OF DATA TYPES AND POINTERS TO THOSE RESPECTIVE DATA TYPES ARE : \n\n");

    printf("Size of (int) (int*) to int (int**): %zu %zu\n", 
           sizeof(int), sizeof(int*));
    printf("\tSize of pointer to int: %zu\n", sizeof(int**));

    printf("Size of (float) (float*) to float (float**): %zu %zu\n", 
           sizeof(float), sizeof(float*));
    printf("\tSize of pointer to float: %zu\n", sizeof(float**));

    printf("Size of (double) (double*) to double (double**): %zu %zu\n", 
           sizeof(double), sizeof(double*));
    printf("\tSize of pointer to double: %zu\n", sizeof(double**));

    printf("Size of (char) (char*) to char (char**): %zu %zu\n", 
           sizeof(char), sizeof(char*));
    printf("\tSize of pointer to char: %zu\n", sizeof(char**));

    printf("Size of (struct Employee): %zu \t Size of pointer to struct Employee: %zu \t Size of pointer to pointer to struct Employee: %zu\n",
           sizeof(struct Employee), sizeof(struct Employee*), sizeof(struct Employee**));

    return 0;
}
