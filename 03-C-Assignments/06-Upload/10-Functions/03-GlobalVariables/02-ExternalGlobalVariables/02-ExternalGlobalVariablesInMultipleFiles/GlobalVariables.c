#include <stdio.h>
#include "01-File.c"
#include "02-File.c"

int global_count = 0;

int main(void)
{
    // functions
    void change_count(void);
    void change_count_one(void);
    void change_count_two(void);
    
    // code
    printf("\n\n");
    
    change_count();
    change_count_one();
    change_count_two();
    
    printf("\n\n");

    return(0);
}

void change_count(void)
{
    global_count = global_count + 1;
    printf("Value of global_count = %d \n", global_count);
}
