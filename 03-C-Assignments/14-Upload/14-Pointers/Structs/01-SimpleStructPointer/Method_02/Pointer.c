#include <stdio.h>
#include <stdlib.h>

// Defining struct
struct MyData
{
    int i;          // Integer member
    float f;       // Float member
    double d;      // Double member
};

int main(void)
{
    // Variable declarations
    int i_size;
    int f_size;
    int d_size;
    int struct_MyData_size;
    int pointer_to_struct_MyData_size;

    struct MyData *pData = NULL; // Pointer to struct MyData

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
    printf("f = %f\n", pData->f);
    printf("d = %lf\n", pData->d);

    // Calculating sizes (in bytes) of the data members of 'struct MyData'
    i_size = sizeof(pData->i);
    f_size = sizeof(pData->f);
    d_size = sizeof(pData->d);

    // Displaying sizes (in bytes) of the data members of 'struct MyData'
    printf("\n\nSIZES (in bytes) OF DATA MEMBERS OF 'struct MyData' ARE:\n\n");
    printf("Size of 'i' = %d bytes\n", i_size);
    printf("Size of 'f' = %d bytes\n", f_size);
    printf("Size of 'd' = %d bytes\n", d_size);

    // Calculating size (in bytes) of the entire struct
    struct_MyData_size = sizeof(struct MyData);
    
    // Calculating size (in bytes) of the pointer to struct
    pointer_to_struct_MyData_size = sizeof(struct MyData *);

    // Displaying sizes (in bytes) of the entire 'struct MyData'
    printf("\n\nSize of 'struct MyData' = %d bytes\n", struct_MyData_size);
    printf("Size of pointer to 'struct MyData' = %d bytes\n", pointer_to_struct_MyData_size);

    // Freeing allocated memory
    if (pData)
    {
        free(pData);
        pData = NULL;
        printf("MEMORY ALLOCATED TO 'struct MyData' HAS BEEN SUCCESSFULLY FREED!!!\n\n");
    }

    return 0;
}
