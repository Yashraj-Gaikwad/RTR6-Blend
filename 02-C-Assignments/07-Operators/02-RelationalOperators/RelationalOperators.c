//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_a;
    int yag_b;
    int yag_result;

    // code
    printf("\n\n");
    printf("Enter One Integer: ");
    scanf("%d", &yag_a);

    printf("\n\n");
    printf("Enter Another Integer: ");
    scanf("%d", &yag_b);

    printf("\n\n");
    printf("If Answer = 0, It is 'FALSE'. \n");
    printf("If Answer = 1, It is 'TRUE'. \n");

    yag_result = (yag_a<yag_b);
    printf("(a < b) A = %d is less than B = %d                  \t Answer = %d \n", yag_a, yag_b, yag_result);

    yag_result = (yag_a>yag_b);
    printf("(a > b) A = %d is greater than B = %d               \t Answer = %d \n", yag_a, yag_b, yag_result);

    yag_result = (yag_a<=yag_b);
    printf("(a <= b) A = %d is less than or equal to B = %d      \t Answer = %d \n", yag_a, yag_b, yag_result);

    yag_result = (yag_a>=yag_b);
    printf("(a >= b) A = %d is greater than or equal to B = %d      \t Answer = %d \n", yag_a, yag_b, yag_result);
    
    yag_result = (yag_a==yag_b);
    printf("(a == b) A = %d is equal to B = %d                  \t Answer = %d \n", yag_a, yag_b, yag_result);
    
    yag_result = (yag_a != yag_b);
    printf("(a != b) A = %d is not equal to B = %d              \t Answer = %d \n", yag_a, yag_b, yag_result);
    

    return (0);
}


