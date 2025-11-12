#include <stdio.h>

extern int global_count;


void change_count_one(void)
{
    global_count = global_count + 1;
    printf("change_count_one(): Value of global_count in 01-File = %d \n", global_count);
}

