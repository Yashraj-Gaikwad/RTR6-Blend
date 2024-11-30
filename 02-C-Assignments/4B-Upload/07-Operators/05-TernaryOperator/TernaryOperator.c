// 

#include <stdio.h>

int main(void)
{
    
    // variable declarations
    int yag_a, yag_b;
    int yag_p, yag_q;
    char yag_ch_result_01, yag_ch_result_02;
    int yag_i_result_01, yag_i_result_02;

    // code
    printf("\n");

    yag_a = 7;
    yag_b = 5;
    
    yag_ch_result_01 = (yag_a > yag_b) ? 'A' : 'B';
    yag_i_result_01 = (yag_a > yag_b) ? yag_a : yag_b;

    printf("Ternary Operator Answer 1 --- %c and %d. \n", yag_ch_result_01, yag_i_result_01);

    yag_p = 30;
    yag_q = 30;
    
    yag_ch_result_02 = (yag_p > yag_q) ? 'P' : 'Q';
    yag_i_result_02 = (yag_p > yag_q) ? yag_p : yag_q;

    printf("Ternary Operator Answer 2 --- %c and %d. \n", yag_ch_result_02, yag_i_result_02);

    return (0);
}

