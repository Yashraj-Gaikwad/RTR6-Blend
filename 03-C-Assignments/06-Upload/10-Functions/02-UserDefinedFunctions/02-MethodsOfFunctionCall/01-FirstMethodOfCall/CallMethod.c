#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int result_sub_yag;
    int a_mul_yag;
    int b_mul_yag;
    int a_div_yag, b_div_yag, result_div_yag;


    // function declaration
    void MyAddition(void);
    int MySubtraction(void);
    void MyMultiplication(int, int);
    int MyDivision(int, int);

    // code 
    MyAddition();

    result_sub_yag = MySubtraction();
    printf("Subtraction yields result = %d \n", result_sub_yag);
    
    printf("\n");
    printf("Enter Integer Value for 'A' for multiplication: ");
    scanf("%d", &a_mul_yag);

    printf("\n");
    printf("Enter Integer Value for 'B' for multiplication: ");
    scanf("%d", &b_mul_yag);

    MyMultiplication(a_mul_yag, b_mul_yag);

    printf("\n");
    printf("Enter Integer Value for 'A' for division: ");
    scanf("%d", &a_div_yag);

    printf("\n");
    printf("Enter Integer Value for 'B' for division: ");
    scanf("%d", &b_div_yag);

    result_div_yag = MyDivision(a_div_yag, b_div_yag);

    printf("\n");
    printf("Division yields result = %d \n", result_div_yag);
    
    printf("\n");

    return(0);
}

void MyAddition(void)
{
    // variable declaration
    int a_yag, b_yag, sum_yag;

    printf("\n");
    printf("Enter Integer Value for 'A' for addition: ");
    scanf("%d", &a_yag);

    printf("\n");
    printf("Enter Integer Value for 'B' for addition: ");
    scanf("%d", &b_yag);


    // code 
    sum_yag = a_yag + b_yag;
    printf("Addition yields result = %d \n", sum_yag);


}

int MySubtraction(void)
{
    // variable declaration
    int a_yag, b_yag, sub_yag;

    printf("\n");
    printf("Enter Integer Value for 'A' for subtraction: ");
    scanf("%d", &a_yag);

    printf("\n");
    printf("Enter Integer Value for 'B' for subtraction: ");
    scanf("%d", &b_yag);


    // code 
    sub_yag = a_yag + b_yag;
    
    return(sub_yag);

}

void MyMultiplication(int a_yag, int b_yag)
{
    // variable declaration
    int mul_yag;

    // code 
    mul_yag = a_yag * b_yag;

    printf("Multiplication yields result = %d \n", mul_yag);
    

}

int MyDivision(int a_yag, int b_yag)
{
    // variable declaration
    int div_yag;

    // code 
    if(a_yag > b_yag)
    {
        div_yag = a_yag / b_yag;
    }
    else
    {
        div_yag = b_yag / a_yag;
    }
    
    
    return(div_yag);

}
