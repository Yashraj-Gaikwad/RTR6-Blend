#include <stdio.h>

int main(void)
{
    unsigned int num;

    void recursive(unsigned int);

    // code
    printf("\n\n");
    printf("Enter any number : \n\n");
    scanf("%u", &num);

    printf("\n\n");
    printf("Output of the recursive funtion: \n\n");

    recursive(num);

    printf("\n\n");

    return(0);
}

void recursive(unsigned int n)
{
    printf("n = %d \n", n);

    if(n > 0)
    {
        recursive(n-1);
    }
}