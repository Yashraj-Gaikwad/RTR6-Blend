// 

#include <stdio.h>

int main(void)
{
    // function prototyes
    void yag_PrintBinaryFormOfNumber(unsigned int);
    
    // variable declarations
    unsigned int yag_a;
    unsigned int yag_b;
    unsigned int yag_result;
    
    // code
    printf("\n");
    printf("Enter An Integer = ");
    scanf("%u", &yag_a);

    printf("\n");
    printf("Enter Another Integer = ");
    scanf("%u", &yag_b);

    printf("\n");
    yag_result = yag_a ^ yag_b;
    printf("Bitwise XOR of \nA = %d (Decimal) and B = %d (Decimal) gives result %d (Deciaml). \n", yag_a, yag_b, yag_result);

    yag_PrintBinaryFormOfNumber(yag_a);
    yag_PrintBinaryFormOfNumber(yag_b);
    yag_PrintBinaryFormOfNumber(yag_result);


    return (0);
}

void yag_PrintBinaryFormOfNumber(unsigned int decimal_number)
{
    // variable declarations
    unsigned int quotient, remainder;
    unsigned int num;
    unsigned int binary_array[8];
    int i;

    // code
    for(i = 0; i < 8; i++)
    {
        binary_array[i] = 0;
    }

    printf("The Binary form of the decimal integer %d is \t = \t", decimal_number);
    num = decimal_number;
    i = 7;

    while(num != 0)
    {
        quotient = num/2;
        remainder = num%2;
        binary_array[i] = remainder;
        num = quotient;
        i--;
    }

    for(i = 0; i < 8; i++)
    {
        printf("%u", binary_array[i]);
    }

    printf("\n");
}

