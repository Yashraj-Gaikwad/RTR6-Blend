//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_age;

    // code
    printf("\n");
    printf("Enter Age : ");
    scanf("%d", &yag_age);

    if(yag_age >= 18)
    {   
        printf("If block \n");
        printf("You are eligible for voting \n");
    }

    else
    {
        printf("Else block \n");
        printf("You are NOT eligible for voting \n");
    }

    return (0);
}



