#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int a_yag, b_yag;

    // function declaration
    void MyAddition(int, int);

    // code 
    printf("\n");
    printf("Enter Integer Value for 'A' : ");
    scanf("%d", &a_yag);

    printf("\n");
    printf("Enter Integer Value for 'B' : ");
    scanf("%d", &b_yag);

    MyAddition(a_yag, b_yag);

    return(0);
}

void MyAddition(int a_yag, int b_yag)
{
    // variable declaration
    int sum_yag;

    // code 
    sum_yag = a_yag + b_yag;

    printf("\n");
    printf("Sum of %d and %d = %d \n", a_yag, b_yag, sum_yag);

}