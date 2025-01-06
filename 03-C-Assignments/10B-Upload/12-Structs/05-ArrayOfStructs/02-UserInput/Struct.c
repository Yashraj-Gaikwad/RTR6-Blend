#include <stdio.h>
#include <string.h>
#include <ctype.h> // For toupper
#include <conio.h> // For getch (Windows specific)

#define NAME_LENGTH 100
#define MARITAL_STATUS 10
#define NUM_EMPLOYEES 5

struct Employee {
    char name[NAME_LENGTH];
    int age;
    float salary;
    char sex;
    char marital_status;
};

void MyGetString(char str[], int str_size);

int main(void) {
    struct Employee EmployeeRecord[NUM_EMPLOYEES];
    
    for (int i = 0; i < NUM_EMPLOYEES; i++) {
        printf("\n\n");
        printf("Enter Employee's Name: ");
        MyGetString(EmployeeRecord[i].name, NAME_LENGTH);

        printf("Enter Employee's Age: ");
        scanf("%d", &EmployeeRecord[i].age);

        printf("\n\n");
        printf("Enter Employee's Sex (M/m for Male, F/f for Female): ");
        EmployeeRecord[i].sex = getch();
        printf("%c\n", EmployeeRecord[i].sex);
        EmployeeRecord[i].sex = toupper(EmployeeRecord[i].sex);

        printf("\n\n");
        printf("Enter Employee's Salary (in Indian Rupees): ");
        scanf("%f", &EmployeeRecord[i].salary);

        printf("\n\n");
        printf("Is The Employee Married? (Y/y for Yes, N/n for No): ");
        EmployeeRecord[i].marital_status = getch();
        printf("%c\n", EmployeeRecord[i].marital_status);
        EmployeeRecord[i].marital_status = toupper(EmployeeRecord[i].marital_status);
    }

    // Displaying employee records
    printf("\n\n");
    printf("********** DISPLAYING EMPLOYEE RECORDS **********\n\n");
    
    for (int i = 0; i < NUM_EMPLOYEES; i++) {
        printf("*********** EMPLOYEE NUMBER %d **********\n\n", (i + 1));
        printf("Name: %s\n", EmployeeRecord[i].name);
        printf("Age: %d years\n", EmployeeRecord[i].age);
        
        if (EmployeeRecord[i].sex == 'M') {
            printf("Sex: Male\n");
        } else if (EmployeeRecord[i].sex == 'F') {
            printf("Sex: Female\n");
        } else {
            printf("Sex: Invalid Data Entered\n");
        }

        printf("Salary: Rs. %.2f\n", EmployeeRecord[i].salary);

        if (EmployeeRecord[i].marital_status == 'Y') {
            printf("Marital Status: Married\n");
        } else if (EmployeeRecord[i].marital_status == 'N') {
            printf("Marital Status: Unmarried\n");
        } else {
            printf("Marital Status: Invalid Data Entered\n");
        }

        printf("\n");
    }

    return 0;
}

void MyGetString(char str[], int str_size) {
    int i = 0;
    char ch = '\0';
    
    do {
        ch = getch();
        
        if (ch == '\r') { // Enter key
            break;
        }
        
        str[i] = ch;
        printf("%c", str[i]);
        
        i++;
        
    } while (i < str_size - 1); // Leave space for null terminator

    str[i] = '\0'; // Null terminate the string
}
