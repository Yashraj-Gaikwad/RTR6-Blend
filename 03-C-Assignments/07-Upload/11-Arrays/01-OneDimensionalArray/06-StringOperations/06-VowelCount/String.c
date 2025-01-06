#include <stdio.h>

#define MAX_STRING_LENGTH 512

int main(void)
{
    //function prototype
    int MyStrlen_yag(char[]);

    //variable declarations
    char chArray_yag[MAX_STRING_LENGTH]; // A Character Array Is A String
    int iStringlength_yag;
    int count_A_yag = 0, count_E_yag = 0, count_I_yag = 0, count_O_yag = 0, count_U_yag = 0; //Initial Counts
    int i_yag;

    //code

    //input
    printf("\n\n");
    printf("Enter A String : \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    //*** STRING OUTPUT***
    printf("\n\n");
    printf("String Entered By You Is\n\n");
    printf("%s\n", chArray_yag);

    iStringlength_yag = MyStrlen_yag(chArray_yag);

    for (i_yag = 0; i_yag < iStringlength_yag; i_yag++)
    {
        switch (chArray_yag[i_yag])
        {
        case 'A':
        case 'a':
            count_A_yag++;
            break;
        case 'E':
        case 'e':
            count_E_yag++;
            break;
        case 'I':
        case 'i':
            count_I_yag++;
            break;
        case 'O':
        case 'o':
            count_O_yag++;
            break;
        case 'U':
        case 'u':
            count_U_yag++;
            break;
        default:
            break;
        }
    }

    printf("\n\n");
    printf("In The String Entered By You, The Vowels And The Number Of Their Occurences Are Are Follows : \n\n");

    printf("'A' Has Occured %d Times ! ! ! \n\n", count_A_yag);
    printf("'E' Has Occured %d Times ! ! ! \n\n", count_E_yag);
    printf("'I' Has Occured %d Times ! ! ! \n\n", count_I_yag);
    printf("'O' Has Occured %d Times ! ! ! \n\n", count_O_yag);
    printf("'U' Has Occured %d Times ! ! ! \n\n", count_U_yag);

    return(0);
}

int MyStrlen_yag(char str_yag[])
{
    //variable declarations
    int j_yag;
    int string_length_yag = 0;

    //code
    // Determine len of string
    for (j_yag = 0; j_yag < MAX_STRING_LENGTH; j_yag++)
    {
        if (str_yag[j_yag] == '\0')
            break;
        else
            string_length_yag++;
    }

    return(string_length_yag);
}
