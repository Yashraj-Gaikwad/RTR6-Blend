#include <stdio.h>
#include <conio.h> // For getch()

// Defining struct
struct MyData {
    int i;
    float f;
    double d;
    char c;
};

// Function prototype
struct MyData AddStructMembers(struct MyData, struct MyData, struct MyData);

int main(void) {
    // Variable declarations
    struct MyData datal, data2, data3, answer_data;

    // *** Input for datal ***
    printf("\n\n********** DATA 1 **********\n\n");
    printf("Enter Integer Value For 'i' Of 'struct MyData datal: ");
    scanf("%d", &datal.i);

    printf("Enter Floating-Point Value For 'f' Of 'struct MyData datal: ");
    scanf("%f", &datal.f);

    printf("Enter 'Double' Value For 'd' Of 'struct MyData datal: ");
    scanf("%lf", &datal.d);

    printf("Enter Character Value For 'c' Of 'struct MyData datal: ");
    datal.c = getch(); // Using getch() to read a character
    printf("%c\n", datal.c);

    // *** Input for data2 ***
    printf("\n\n********** DATA 2 **********\n\n");
    printf("Enter Integer Value For 'i' Of 'struct MyData data2: ");
    scanf("%d", &data2.i);

    printf("Enter Floating-Point Value For 'f' Of 'struct MyData data2: ");
    scanf("%f", &data2.f);

    printf("Enter 'Double' Value For 'd' Of 'struct MyData data2: ");
    scanf("%lf", &data2.d);

    printf("Enter Character Value For 'c' Of 'struct MyData data2: ");
    data2.c = getch();
    printf("%c\n", data2.c);

    // *** Input for data3 ***
    printf("\n\n********** DATA 3 **********\n\n");
    printf("Enter Integer Value For 'i' Of 'struct MyData data3: ");
    scanf("%d", &data3.i);

    printf("Enter Floating-Point Value For 'f' Of 'struct MyData data3: ");
    scanf("%f", &data3.f);

    printf("Enter 'Double' Value For 'd' Of 'struct MyData data3: ");
    scanf("%lf", &data3.d);

    printf("Enter Character Value For 'c' Of 'struct MyData data3: ");
    data3.c = getch();
    printf("%c\n", data3.c);

    // Calling function AddStructMembers() to add the members
    answer_data = AddStructMembers(datal, data2, data3);
    
    // Displaying the answer
    printf("\n\n********** ANSWER *********\n\n");
    printf("answer_data.i: %d\n", answer_data.i);
    printf("answer_data.f: %f\n", answer_data.f);
    printf("answer_data.d: %lf\n", answer_data.d);
    
    // Assigning characters from each struct to answer_data.c
    answer_data.c = datal.c; // or you can choose any of the three
    printf("answer_data.c (from datal): %c\n", answer_data.c);
    
    answer_data.c = data2.c;
    printf("answer_data.c (from data2): %c\n", answer_data.c);
    
    answer_data.c = data3.c;
    printf("answer_data.c (from data3): %c\n", answer_data.c);

    return 0;
}

// Function to add members of three structs
struct MyData AddStructMembers(struct MyData md_one, struct MyData md_two, struct MyData md_three) {
    // Variable declarations
    struct MyData answer;

    // Adding respective members
    answer.i = md_one.i + md_two.i + md_three.i;
    answer.f = md_one.f + md_two.f + md_three.f;
    answer.d = md_one.d + md_two.d + md_three.d;

    return answer;
}
