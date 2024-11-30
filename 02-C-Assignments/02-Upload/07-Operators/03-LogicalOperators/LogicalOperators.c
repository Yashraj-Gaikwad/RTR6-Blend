//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_a;
    int yag_b;
    int yag_c;
    int yag_result;

    // code
    printf("\n");
    printf("Enter First Integer: ");
    scanf("%d", &yag_a);

    printf("\n");
    printf("Enter Second Integer: ");
    scanf("%d", &yag_b);

    printf("\n");
    printf("Enter Third Integer: ");
    scanf("%d", &yag_c);

    printf("\n");
    printf("If Answer = 0, It is 'FALSE' \n");
    printf("If Answer = 1, It is 'TRUE' \n");

    yag_result = (yag_a<=yag_b) && (yag_b!=yag_c);
    printf("LOGICAL AND &&: answer = TRUE or 1 if and only if both conditions are true else the answer is false or 0 if anyone or both conditions are false. \n");
    printf("A = %d is less than or equal to B = %d is Not Equal to C = %d   \t Answer = %d \n", yag_a, yag_b, yag_c, yag_result);

    yag_result = (yag_b>=yag_a) || (yag_a == yag_c);
    printf("LOGICAL AND ||: answer = FALSE or 0 if and only if both conditions are false else the answer is TRUE or 1 if anyone or both conditions are true. \n");
    printf("A = %d is less than or equal to B = %d is Not Equal to C = %d   \t Answer = %d \n", yag_a, yag_b, yag_c, yag_result);

    yag_result = !yag_a;
    printf("A = %d and using Logical Not ! operator on A gives result = %d \n", yag_a, yag_result);

    yag_result = !yag_b;
    printf("B = %d and using Logical Not ! operator on B gives result = %d \n", yag_b, yag_result);

    yag_result = !yag_c;
    printf("A = %d and using Logical Not ! operator on C gives result = %d \n", yag_c, yag_result);

    yag_result = (!(yag_a<=yag_b) && !(yag_b!=yag_c));
    printf("LOGICAL NOT ! on a <= b AND b != c gives result = %d\n", yag_result);

    printf("\n");

    yag_result = (!(yag_b>=yag_a) || !(yag_b!=yag_c));
    printf("LOGICAL NOT ! on b >= a AND b != c gives result = %d\n", yag_result);

    printf("\n");

    yag_result = (!(yag_b>=yag_a) || (yag_a==yag_c));
    printf("LOGICAL NOT ! on b >= a OR a == c gives result = %d\n", yag_result);

    printf("\n");


    return (0);
}



