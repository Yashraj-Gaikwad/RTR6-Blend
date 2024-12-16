#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    
    // function declaration
    void MyAddition(void);

    // code 
    MyAddition();

    return(0);
}

void MyAddition(void)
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

    printf("\n");
    printf("Sum of %d and %d = %d \n", a_yag, b_yag, sum_yag);

}