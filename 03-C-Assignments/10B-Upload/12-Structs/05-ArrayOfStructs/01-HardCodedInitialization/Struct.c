#include <stdio.h>
#include <string.h> // Include string.h for strcpy

#define NAME_LENGTH 100
#define MARITAL_STATUS 10

struct Employee {
    char name[NAME_LENGTH];
    int age;
    float salary;
    char sex;
    char marital_status[MARITAL_STATUS];
};

int main(void) {
    // Variable declarations
    struct Employee EmployeeRecord[5]; // An array of 5 structs - Each being type 'struct Employee'
    
    // Hard-coded employee names
    char employee_rajesh[] = "Rajesh";
    char employee_sameer[] = "Sameer";
    char employee_kalyani[] = "Kalyani";
    char employee_sonali[] = "Sonali";
    char employee_shantanu[] = "Shantanu";

    int i;

    // Hard-coded initialization of array of 'struct Employee'
    
    // Employee 1
    strcpy(EmployeeRecord[0].name, employee_rajesh);
    EmployeeRecord[0].age = 30;
    EmployeeRecord[0].sex = 'M';
    EmployeeRecord[0].salary = 50000.0f;
    strcpy(EmployeeRecord[0].marital_status, "Unmarried");

    // Employee 2
    strcpy(EmployeeRecord[1].name, employee_sameer);
    EmployeeRecord[1].age = 32;
    EmployeeRecord[1].sex = 'M';
    EmployeeRecord[1].salary = 60000.0f;
    strcpy(EmployeeRecord[1].marital_status, "Married");

    // Employee 3
    strcpy(EmployeeRecord[2].name, employee_kalyani);
    EmployeeRecord[2].age = 29;
    EmployeeRecord[2].sex = 'F';
    EmployeeRecord[2].salary = 62000.0f;
    strcpy(EmployeeRecord[2].marital_status, "Unmarried");

    // Employee 4
    strcpy(EmployeeRecord[3].name, employee_sonali);
    EmployeeRecord[3].age = 33;
    EmployeeRecord[3].sex = 'F';
    EmployeeRecord[3].salary = 50000.0f;
    strcpy(EmployeeRecord[3].marital_status, "Married");

    // Employee 5
    strcpy(EmployeeRecord[4].name, employee_shantanu);
    EmployeeRecord[4].age = 35;
    EmployeeRecord[4].sex = 'M';
    EmployeeRecord[4].salary = 55000.0f;
    strcpy(EmployeeRecord[4].marital_status, "Married");

    // Displaying employee records
    printf("\n\n");
    printf("****** DISPLAYING EMPLOYEE RECORDS ******\n\n");
    
    for (i = 0; i < 5; i++) {
        printf("****** EMPLOYEE NUMBER %d ******\n\n", (i + 1));
        printf("Name: %s\n", EmployeeRecord[i].name);
        printf("Age: %d years\n", EmployeeRecord[i].age);
        
        printf("Sex: ");
        if (EmployeeRecord[i].sex == 'M' || EmployeeRecord[i].sex == 'm') {
            printf("Male\n");
        } else {
            printf("Female\n");
        }

        printf("Salary: Rs. %.2f\n", EmployeeRecord[i].salary);
        printf("Marital Status: %s\n", EmployeeRecord[i].marital_status);
        printf("\n");
    }

    return 0;
}
