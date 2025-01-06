#include <stdio.h>

int main(void)
{
    int a_yag = 0;

    // functions
    void change_count(void);
    
    // code
    printf("\n\n");
    printf("A = %d \n", a_yag);

    change_count();
    change_count();
    change_count();
    
    printf("\n\n");

    return(0);
}

void change_count(void)
{
    static int local_count = 0;
    local_count++;

    printf("Local Count = %d \n", local_count);
}

