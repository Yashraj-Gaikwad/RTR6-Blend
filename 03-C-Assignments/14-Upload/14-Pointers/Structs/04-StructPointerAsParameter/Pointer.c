#include <stdio.h>
#include <stdlib.h>

// Defining struct
struct MyData
{
    int i;          // Integer member
    float f;       // Float member
    double d;      // Double member
};

// Function prototype
void ChangeValues(struct MyData *pParam_Data);

int main(void)
{
    // Variable declarations
    struct MyData *pData = NULL;

    // Code to allocate memory for struct MyData
    printf("\n\n");
    
    pData = (struct MyData *)malloc(sizeof(struct MyData));
    if (pData == NULL)
    {
        printf("FAILED TO ALLOCATE MEMORY TO 'struct MyData'!!! EXITING NOW...\n\n");
        exit(1);
    }
    else
    {
        printf("SUCCESSFULLY ALLOCATED MEMORY TO 'struct MyData'!!!\n\n");
    }

    // Assigning data values to the data members of 'struct MyData'
    pData->i = 30;
    pData->f = 11.45f;
    pData->d = 1.2995;

    // Displaying values of the data members of 'struct MyData'
    printf("\n\nDATA MEMBERS OF 'struct MyData' ARE:\n\n");
    printf("i = %d\n", pData->i);
    printf("f = %.4f\n", pData->f);
    printf("d = %.1f\n", pData->d);

    // Change values using function
    ChangeValues(pData);

    // Displaying updated values of the data members of 'struct MyData'
    printf("\n\nDATA MEMBERS OF 'struct MyData' AFTER CHANGE ARE:\n\n");
    printf("i = %d\n", pData->i);
    printf("f = %.4f\n", pData->f);
    printf("d = %.1f\n", pData->d);

    // Freeing allocated memory
    if (pData)
    {
        free(pData);
        pData = NULL;
        printf("MEMORY ALLOCATED TO 'struct MyData' HAS BEEN SUCCESSFULLY FREED!!!\n\n");
    }

    return 0;
}

// Function to change values in struct MyData
void ChangeValues(struct MyData *pParam_Data)
{
    // Code to change values
    pParam_Data->i = 9;
    pParam_Data->f = 8.2f;
    pParam_Data->d = 6.1998;

    // Alternative way to access struct members
    /*
      (*pParam_Data).i = 9;
      (*pParam_Data).f = 8.2f;
      (*pParam_Data).d = 6.1998;
     */
}
