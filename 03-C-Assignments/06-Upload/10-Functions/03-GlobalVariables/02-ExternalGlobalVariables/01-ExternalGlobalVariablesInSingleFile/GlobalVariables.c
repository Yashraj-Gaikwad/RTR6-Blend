#include <stdio.h>

int main(void)
{
    
    // functions
    void change_count(void);
    
    extern int global_count;

    
    // code
    printf("\n\n");
    printf("main(): Value of global_count before change_count() = %d \n", global_count);
    change_count();
    printf("main(): Value of global_count before change_count() = %d \n", global_count);
    
    printf("\n\n\n\n");

    return(0);
}

int global_count = 0;

void change_count(void)
{
    global_count = 5;
    printf("Value of global_count in change_count() = %d \n", global_count);
}