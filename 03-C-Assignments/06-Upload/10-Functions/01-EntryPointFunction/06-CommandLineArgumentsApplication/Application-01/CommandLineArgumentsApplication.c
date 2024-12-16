#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int yag_i;
    int yag_num;
    int yag_sum = 0;

    // code
    if(argc == 1)
    {
        printf("\n");
        printf("No numbers given for addition \n");
        printf("Usage: CommandlineArgumentsApplication <first number> <second number>\n");

        exit(0);
    }

    printf("\n");
    printf("Sum of all integer command line arguments is: \n");

    for(yag_i = 1; yag_i < argc; yag_i++)
    {
        yag_num = atoi(argv[yag_i]);
        yag_sum = yag_sum + yag_num;
    }

    printf("Sum = %d \n", yag_sum);

    return(0);
}
