#include <stdio.h>

#define MAX_NUMBER(a, b) ((a > b) ? a : b)

int main(int argc, char *argv[], char *envp[])
{
    // Variable Declarations
    int iNum_01_yag, iNum_02_yag, iResult_yag;
    float fNum_01_yag, fNum_02_yag, fResult_yag;

    // Integer Comparison
    printf("Enter An Integer Number: ");
    scanf("%d", &iNum_01_yag);

    printf("Enter Another Integer Number: ");
    scanf("%d", &iNum_02_yag);

    iResult_yag = MAX_NUMBER(iNum_01_yag, iNum_02_yag);
    printf("Result Of Macro Function MAX_NUMBER() %d\n", iResult_yag);

    // Floating-Point Comparison
    printf("Enter A Floating Point Number: ");
    scanf("%f", &fNum_01_yag);

    printf("Enter Another Floating Point Number: ");
    scanf("%f", &fNum_02_yag);

    fResult_yag = MAX_NUMBER(fNum_01_yag, fNum_02_yag);
    printf("Result Of Macro Function MAX_NUMBER() %f\n", fResult_yag);

    return 0;
}
