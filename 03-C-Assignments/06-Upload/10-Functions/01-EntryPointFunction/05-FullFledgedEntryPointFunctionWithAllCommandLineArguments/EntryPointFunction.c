#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int yag_i;

    // code
    printf("\n");
    printf("Hello World ! \n");
    printf("\n");
    printf("No. of command line arguments = %d \n", argc);

    printf("\n");
    printf("Command line arguments passed to this program are: \n");

    printf("\n");
    for(yag_i = 0; yag_i < argc; yag_i++)
    {
        printf("Command line argument no. %d = %s \n", (yag_i + 1), argv[yag_i]);
    }

    printf("\n");
    printf("First 20 Enviornmental Variables passed to this program are: \n");
    printf("\n");
    for(yag_i = 0; yag_i < 20; yag_i++)
    {
        printf("Enviornment Variable no. %d = %s \n", (yag_i + 1), envp[yag_i]);
    }

    return(0);
}
