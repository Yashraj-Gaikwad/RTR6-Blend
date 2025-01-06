#include <stdio.h>

#define MAX_STRING_LENGTH 512

#define SPACE ' '
#define FULLSTOP '.'
#define COMMA ','
#define EXCLAMATION '!'
#define QUESTION_MARK '?'

int main(void)
{
    //function prototype
    int MyStrlen_yag(char[]);
    char MyToUpper_yag(char);

    //variable declarations
    char chArray_yag[MAX_STRING_LENGTH], chArray_CapitalizedFirstLetterOfEveryWord_yag[MAX_STRING_LENGTH]; // A Character Array Is A String
    int iStringLength_yag;
    int i_yag, j_yag;

    //code

    //***STRING INPUT***
    printf("\n\n");
    printf("Enter A String : \n\n");
    gets_s(chArray_yag, MAX_STRING_LENGTH);

    iStringLength_yag = MyStrlen_yag(chArray_yag);
    j_yag = 0;
    for (i_yag = 0; i_yag < iStringLength_yag; i_yag++)
    {
        if (i_yag == 0) 
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag] = MyToUpper_yag(chArray_yag[i_yag]); 

        else if (chArray_yag[i_yag] == SPACE) 
        {
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag] = chArray_yag[i_yag];
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag + 1] = MyToUpper_yag(chArray_yag[i_yag + 1]);

            
            j_yag++; i_yag++;
        }

        else if ((chArray_yag[i_yag] == FULLSTOP || chArray_yag[i_yag] == COMMA || 
                  chArray_yag[i_yag] == EXCLAMATION || chArray_yag[i_yag] == QUESTION_MARK) && 
                 (chArray_yag[i_yag] != SPACE)) 
        {
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag] = chArray_yag[i_yag];
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag + 1] = SPACE;
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag + 2] = MyToUpper_yag(chArray_yag[i_yag + 1]);

            
            j_yag = j_yag + 2; i_yag++;
        }

        else
            chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag] = chArray_yag[i_yag];

        j_yag++;
    }

    chArray_CapitalizedFirstLetterOfEveryWord_yag[j_yag] = '\0';

    //***STRING OUTPUT***
    printf("\n\n");
    printf("String Entered By You Is  \n\n");
    printf("%s\n", chArray_yag);

    printf("\n\n");
    printf("String After Capitalizing First Letter Of Every Word\n\n");
    printf("%s\n", chArray_CapitalizedFirstLetterOfEveryWord_yag);

    return(0);
}

int MyStrlen_yag(char str_yag[])
{
    //variable declarations
    int j_yag;
    int string_length_yag = 0;

    //code
    
    for (j_yag = 0; j_yag < MAX_STRING_LENGTH; j_yag++)
    {
        if (str_yag[j_yag] == '\0')
            break;
        else
            string_length_yag++;
    }
    return(string_length_yag);
}

char MyToUpper_yag(char ch_yag)
{
    //variable declaration
    int num_yag;
    int c_yag;

    //code
    num_yag = 'a' - 'A';

    if (ch_yag >= 'a' && ch_yag <= 'z')
        return (ch_yag - num_yag);
    else
        return ch_yag;
}
