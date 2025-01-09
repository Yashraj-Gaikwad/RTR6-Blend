#include <stdio.h>

// Function declarations
int AddIntegers(int a, int b);
int SubtractIntegers(int a, int b);
float AddFloats(float f_num1, float f_num2);

// Typedef for function pointers
typedef int (*AddIntsFnPtr)(int, int);
typedef float (*AddFloatsFnPtr)(float, float);

int main(void)
{
    // Variable declarations
    AddIntsFnPtr ptrAddTwoIntegers = NULL;
    AddIntsFnPtr ptrFunc = NULL;
    AddFloatsFnPtr ptrAddTwoFloats = NULL;

    int iAnswer = 0;
    float fAnswer = 0.0f;

    // Assign function pointers
    ptrAddTwoIntegers = AddIntegers;
    iAnswer = ptrAddTwoIntegers(9, 30);
    
    printf("\n\n");
    printf("Sum Of Integers = %d\n\n", iAnswer);

    ptrFunc = SubtractIntegers;
    iAnswer = ptrFunc(9, 30);
    
    printf("\n\n");
    printf("Subtraction Of Integers = %d\n\n", iAnswer);

    ptrAddTwoFloats = AddFloats;
    fAnswer = ptrAddTwoFloats(11.45f, 8.2f);
    
    printf("\n\n");
    printf("Sum Of Floating-Point Numbers = %f\n\n", fAnswer);

    return 0;
}

// Function to add two integers
int AddIntegers(int a, int b)
{
    return a + b; // Return the sum of a and b
}

// Function to subtract two integers
int SubtractIntegers(int a, int b)
{
    int c;
    
    if (a > b)
        c = a - b; // If a is greater than b
    else
        c = b - a; // If b is greater than or equal to a
    
    return c; // Return the absolute difference
}

// Function to add two floating-point numbers
float AddFloats(float f_num1, float f_num2)
{
    return f_num1 + f_num2; // Return the sum of f_num1 and f_num2
}
