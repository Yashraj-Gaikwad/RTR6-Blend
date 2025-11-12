#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations
    int yag_i;
    
    // code
    if(argc != 4)
    {
        printf("\n");
        printf("Invaild Usage! \n");
        printf("Usage: CommandlineArgumentsApplication <first name> <middle name> <surname name>\n");

        exit(0);
    }

    printf("\n");
    printf("Your full name is: \n");

    for(yag_i = 1; yag_i < argc; yag_i++)
    {
        printf("%s", argv[yag_i]);
    }


    return(0);
}
