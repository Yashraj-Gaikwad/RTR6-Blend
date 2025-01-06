#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int r_yag;
    int num_01_yag; 
    int num_02_yag;
    int num_03_yag;
    int num_04_yag;

    // function declaration
    int MyAddition(int, int);


    // code
    num_01_yag = 10;
    num_02_yag = 20;
    num_03_yag = 30;
    num_04_yag = 40;

    r_yag = MyAddition(MyAddition(num_01_yag, num_02_yag), MyAddition(num_03_yag, num_04_yag));

    printf("\n\n");
    printf("%d + %d + %d + %d = %d \n", num_01_yag, num_02_yag, num_03_yag, num_04_yag, r_yag);
    printf("\n\n");

    return (0);
}

int MyAddition(int a, int b)
{
    int sum;
    sum = a + b;

    return(sum);
}