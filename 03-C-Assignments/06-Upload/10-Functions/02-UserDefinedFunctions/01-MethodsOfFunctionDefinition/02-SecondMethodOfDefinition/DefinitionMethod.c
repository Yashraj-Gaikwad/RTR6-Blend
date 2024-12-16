#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int result_yag;

    // function declaration
    int MyAddition(void);

    // code 
    result_yag = MyAddition();

    printf("\n");
    printf("Sum = %d \n", result_yag);

    return(0);
}

int MyAddition(void)
{
    // variable declaration
    int a_yag, b_yag, sum_yag;

    // code 
    printf("\n");
    printf("Enter Integer Value for 'A' : ");
    scanf("%d", &a_yag);

    printf("\n");
    printf("Enter Integer Value for 'B' : ");
    scanf("%d", &b_yag);

    sum_yag = a_yag + b_yag;

    return(sum_yag);
}