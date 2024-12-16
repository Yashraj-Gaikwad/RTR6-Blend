// 

#include <stdio.h>

int main(void)
{
    // function prototyes
    void yag_PrintBinaryFormOfNumber(unsigned int);
    
    // variable declarations
    unsigned int yag_a;
    unsigned int yag_num_bits;
    unsigned int yag_result;
    
    // code
    printf("\n");
    printf("Enter An Integer = ");
    scanf("%u", &yag_a);

    printf("\n");
    printf("How many bits do you want to shift to right? A = %d ", yag_a);
    scanf("%u", &yag_num_bits);

    printf("\n");
    yag_result = yag_a >> yag_num_bits;
    printf("Bitwise Right Shift of \nA = %d (Decimal) by Bits = %d gives result %d (Decimal). \n", yag_a, yag_num_bits, yag_result);

    yag_PrintBinaryFormOfNumber(yag_a);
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

