#include <stdio.h>

int main(int argc, char *argv[], char *envp[])
{
    // variable declarations

    // function declaration
    void display_information(void);
    void Function_Country(void);

    // code
    display_information();
    Function_Country();

    return (0);
}

void display_information(void)
{
    // funtion prototypes
    void Function_My(void);
    void Function_Name(void);
    void Function_Is(void);
    void Function_FirstName(void);
    void Function_MiddleName(void);
    void Function_Surname(void);
    void Function_OfAMC(void);

    // code
    // Function calls
    Function_My();
    Function_Name();
    Function_Is();
    Function_FirstName();
    Function_MiddleName();
    Function_Surname();
    Function_OfAMC();
}

void Function_My(void)
{
    // code
    printf("\n\n");
    printf("My");
}

void Function_Name(void)
{
    // code
    printf("\n\n");
    printf("Name");
}

void Function_Is(void)
{
    // code
    printf("\n\n");
    printf("Is");
}

void Function_FirstName(void)
{
    // code
    printf("\n\n");
    printf("Yashraj");
}

void Function_MiddleName(void)
{
    // code
    printf("\n\n");
    printf("Abhay");
}

void Function_Surname(void)
{
    // code
    printf("\n\n");
    printf("Gaikwad");
}

void Function_OfAMC(void)
{
    // code
    printf("\n\n");
    printf("Of Astromedicomp");
}

void Function_Country(void)
{
    // code
    printf("\n\n");
    printf("I live in India");
    printf("\n\n");
}