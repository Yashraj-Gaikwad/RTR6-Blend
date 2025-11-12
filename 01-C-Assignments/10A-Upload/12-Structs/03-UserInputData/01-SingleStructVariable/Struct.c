#include <stdio.h>
#include <conio.h>

struct MyData
{
    int i;
    float f;
    double d;
    char ch;
};

int main(void)
{
    struct MyData data; // Declaring a single struct variable

    // User Input For Values Of Data Members Of 'struct MyData'
    printf("\n\n");
    
    printf("Enter Integer Value For Data Member 'i' Of 'struct MyData': ");
    scanf("%d", &data.i);

    printf("Enter Floating-Point Value For Data Member 'f' Of 'struct MyData': ");
    scanf("%f", &data.f);

    printf("Enter 'Double' Value For Data Member 'd' Of 'struct MyData': ");
    scanf("%lf", &data.d);

    printf("Enter Character Value For Data Member 'ch' Of 'struct MyData': ");
    data.ch = getch();

    // Display Values Of Data Members Of 'struct MyData'
    printf("\n\n");
    printf("DATAMEMBERS OF 'struct MyData' ARE: \n\n");
    printf("i: %d\n", data.i);
    printf("f: %f\n", data.f);
    printf("d: %lf\n", data.d);
    printf("c: %c\n\n", data.ch);

    return 0;
}
