#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int r_yag;
    int num_01_yag; 
    int num_02_yag;
    
    // function declaration
    int MyAddition(int, int);


    // code
    num_01_yag = 10;
    num_02_yag = 20;
    

    printf("\n\n\n\n");
    printf("%d + %d = %d \n", num_01_yag, num_02_yag, MyAddition(num_01_yag, num_02_yag));
    printf("\n\n\n\n");

    return (0);
}

int MyAddition(int a, int b)
{
    int Add(int, int);

    return(Add(a, b));
}

int Add(int x, int y)
{
    return (x+y);
}