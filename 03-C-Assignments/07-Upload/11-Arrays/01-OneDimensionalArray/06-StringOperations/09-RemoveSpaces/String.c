#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    //function prototype
    int MyStrlen_yag(char[]);
    void MyStrcpy_yag(char[], char[]); 

    //variable declarations
    char chArray_yag[MAX_STRING_LENGTH], chArray_SpacesRemoved_yag[MAX_STRING_LENGTH]; // A Character Array Is A String
    int iStringlength_yag;
    int i_yag, j_yag;

    //code

    //***STRING INPUT***
    printf("\n\n");
    printf("Enter A String : \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    iStringlength_yag = MyStrlen_yag(chArray_yag);
    j_yag = 0;
    for (i_yag = 0; i_yag < iStringlength_yag; i_yag++)
    {
        if (chArray_yag[i_yag] != 32) // 32 is ASCII for space
        {
            chArray_SpacesRemoved_yag[j_yag] = chArray_yag[i_yag];
            j_yag++;
        }
    }
    chArray_SpacesRemoved_yag[j_yag] = '\0';

    //***STRING OUTPUT***
    printf("\n\n");
    printf("String Entered By You Is : \n\n");
    printf("%s\n", chArray_yag);

    printf("\n\n");
    printf("String After Removing Spaces Is : \n\n");
    printf("%s\n", chArray_SpacesRemoved_yag);

    return(0);
}

int MyStrlen_yag(char str_yag[])
{
    //variable declarations
    int j_yag;
    int string_length_yag = 0;

    //code
    // length
    for (j_yag = 0; j_yag < MAX_STRING_LENGTH; j_yag++)
    {
        if (str_yag[j_yag] == '\0')
            break;
        else
            string_length_yag++;
    }

    return(string_length_yag);
}
