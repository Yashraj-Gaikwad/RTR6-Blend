#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    //function prototype
    int MyStrlen_yag(char[]);
    void MyStrcpy_yag(char[], char[]); 

    //variable declarations
    char chArray_yag[MAX_STRING_LENGTH]; // A Character Array Is A String
    int iStringLength_yag;
    int i_yag;
    int word_count_yag = 0, space_count_yag = 0;

    //code

    //***STRING INPUT***
    printf("\n\n");
    printf("Enter A String : \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    iStringLength_yag = MyStrlen_yag(chArray_yag);

    for (i_yag = 0; i_yag < iStringLength_yag; i_yag++)
    {
        switch (chArray_yag[i_yag])
        {
        case 32: // space
            space_count_yag++;
            break;
        default:
            break;
        }
    }

    word_count_yag = space_count_yag + 1;

    //*** STRING OUTPUT***
    printf("\n\n");
    printf("String Entered By You Is \n\n");
    printf("%s\n", chArray_yag);

    printf("\n\n");
    printf("Number Of Spaces In The Input String= %d\n\n", space_count_yag);
    printf("Number Of Words In The Input String= %d\n\n", word_count_yag); 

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
