#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#define NAME_LENGTH 162

// Defining struct
struct Employee
{
    char name[NAME_LENGTH];
    int age;
    char sex;
    float salary;
    char marital_status;
};

// Function prototype
void MyGetString(char str[], int str_size);

int main(void)
{
    // Variable declarations
    struct Employee *pEmployeeRecord = NULL;
    int num_employees, i;

    // Code to get the number of employees
    printf("\n\n");
    printf("Enter Number Of Employees Whose Details You Want To Record: ");
    scanf("%d", &num_employees);

    // Allocate memory for the array of Employee structs
    pEmployeeRecord = (struct Employee *)malloc(sizeof(struct Employee) * num_employees);
    if (pEmployeeRecord == NULL)
    {
        printf("FAILED TO ALLOCATE MEMORY FOR %d EMPLOYEES!!! EXITING NOW...\n\n", num_employees);
        exit(1);
    }
    else
    {
        printf("SUCCESSFULLY ALLOCATED MEMORY FOR %d EMPLOYEES!!!\n\n", num_employees);
    }

    // User input initialization of array of 'struct Employee'
    for (i = 0; i < num_employees; i++)
    {
        printf("\n\n********* DATA ENTRY FOR EMPLOYEE NUMBER %d *********\n\n", i + 1);
        
        printf("Enter Employee Name: ");
        MyGetString(pEmployeeRecord[i].name, NAME_LENGTH);

        printf("\nEnter Employee's Age (in years): ");
        scanf("%d", &pEmployeeRecord[i].age);

        printf("\nEnter Employee's Sex (M/m For Male, F/f For Female): ");
        pEmployeeRecord[i].sex = getchar(); // Using getchar() to read a single character
        pEmployeeRecord[i].sex = toupper(pEmployeeRecord[i].sex); // Convert to uppercase

        printf("\nEnter Employee's Salary (in Indian Rupees): ");
        scanf("%f", &pEmployeeRecord[i].salary);

        printf("\nIs The Employee Married? (Y/y For Yes, N/n For No): ");
        pEmployeeRecord[i].marital_status = getchar();
        pEmployeeRecord[i].marital_status = toupper(pEmployeeRecord[i].marital_status); // Convert to uppercase
    }

    // Displaying employee records
    printf("\n\n********** DISPLAYING EMPLOYEE RECORDS **********\n");
    
    for (i = 0; i < num_employees; i++)
    {
        printf("\nEMPLOYEE NUMBER %d\n", i + 1);
        printf("Name: %s\n", pEmployeeRecord[i].name);
        printf("Age: %d years\n", pEmployeeRecord[i].age);
        
        if (pEmployeeRecord[i].sex == 'M')
            printf("Sex: Male\n");
        else if (pEmployeeRecord[i].sex == 'F')
            printf("Sex: Female\n");
        else
            printf("Sex: Invalid Data Entered\n");
        
        printf("Salary: Rs. %.2f\n", pEmployeeRecord[i].salary);
        
        if (pEmployeeRecord[i].marital_status == 'Y')
            printf("Marital Status: Married\n");
        else if (pEmployeeRecord[i].marital_status == 'N')
            printf("Marital Status: Unmarried\n");
        else
            printf("Marital Status: Invalid Data Entered\n");
        
        printf("\n");
    }

    // Freeing allocated memory
    if (pEmployeeRecord)
    {
        free(pEmployeeRecord);
        pEmployeeRecord = NULL;
        printf("MEMORY ALLOCATED TO %d EMPLOYEES HAS BEEN SUCCESSFULLY FREED!!!\n\n", num_employees);
    }

    return 0;
}

// Simple rudimentary implementation of MyGetString()
void MyGetString(char str[], int str_size)
{
    // Variable declarations
    int i = 0;
    char ch;

    // Code to read a string from input
    while ((ch = getchar()) != '\n' && i < str_size - 1)
    {
        str[i++] = ch;
        putchar(ch); // Echo the character back to the console
    }
    
    str[i] = '\0'; // Null-terminate the string
}
