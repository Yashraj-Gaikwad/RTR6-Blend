//

#include <stdio.h>

int main(void)
{
    // variable declarations
    int yag_num;

    // code
    printf("Enter Value for num: \n");
    scanf("%d", &yag_num);

    if (yag_num < 0)
    {
        printf("Num = %d is less than 0 (negative) \n", yag_num);
    }

    else
    {

        if ((yag_num > 0) && (yag_num <= 100))
        {
            printf("Num = %d is between 0 and 100 (positive) \n", yag_num);
        }

        else
        {

            if ((yag_num > 100) && (yag_num <= 200))
            {
                printf("Num = %d is between 100 and 200 (positive) \n", yag_num);
            }

            else
            {

                if ((yag_num > 200) && (yag_num <= 300))
                {
                    printf("Num = %d is between 200 and 300 (positive) \n", yag_num);
                }

                else
                {

                    if ((yag_num > 300) && (yag_num <= 400))
                    {
                        printf("Num = %d is between 300 and 400 (positive) \n", yag_num);
                    }
                    else
                    {

                        if ((yag_num > 400) && (yag_num <= 500))
                        {
                            printf("Num = %d is between 400 and 500 (positive) \n", yag_num);
                        }

                        else
                        {

                            if (yag_num > 500)
                            {
                                printf("Num = %d is greater than 500 (positive) \n", yag_num);
                            }
                        }
                    }
                }
            }
        }
    }

    return (0);
}
