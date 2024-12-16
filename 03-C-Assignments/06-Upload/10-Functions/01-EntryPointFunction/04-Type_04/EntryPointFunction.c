#include <stdio.h>

int main(int argc, char *argv[])
{
    // variable declarations
    int yag_i;

    // code
    printf("Hello World ! \n");
    printf("No. of command line arguments = %d \n", argc);

    printf("command line arguments passed to this program are: \n");

    for(yag_i = 0; yag_i < argc; yag_i++)
    {
        printf("command line argument no. %d = %s \n", (yag_i + 1), argv[yag_i]);
    }

    return(0);
}
