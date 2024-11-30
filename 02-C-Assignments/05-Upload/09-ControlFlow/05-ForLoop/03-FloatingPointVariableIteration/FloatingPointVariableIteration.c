#include <stdio.h>

int main(void)
{
    // variable declarations
    float yag_f;
    float yag_f_num = 1.7f;
    
    // code
    printf("\n");
    
    printf("Printing Numbers %f to %f: \n", yag_f_num, yag_f_num * 10.0f);

    for(yag_f = yag_f_num; yag_f <= yag_f_num * 10.0f; yag_f+=yag_f_num)
    {
        printf("\t %f \n", yag_f);
    }
    

    printf("\n");
    return (0);
}
