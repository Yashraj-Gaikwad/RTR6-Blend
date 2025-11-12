#include <stdio.h>
#include <stdlib.h>

// Defining struct
struct MyData
{
    int *ptr_i;     // Pointer to an integer
    int i;          // Integer member

    float *ptr_f;   // Pointer to a float
    float f;        // Float member

    double *ptr_d;  // Pointer to a double
    double d;       // Double member
};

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

    // Assigning values to the data members of 'struct MyData'
    pData->i = 9;
    pData->ptr_i = &(pData->i);

    pData->f = 11.45f;
    pData->ptr_f = &(pData->f);

    pData->d = 36.121995;
    pData->ptr_d = &(pData->d);

    // Displaying values of the data members of 'struct MyData'
    printf("\n\n");
    
    printf("i = %d\n", *(pData->ptr_i));
    printf("Address Of 'i' = %p\n", (void*)pData->ptr_i);

    printf("\n\n");
    
    printf("f = %f\n", *(pData->ptr_f));
    printf("Address Of 'f' = %p\n", (void*)pData->ptr_f);

    printf("\n\n");
    
    printf("d = %lf\n", *(pData->ptr_d));
    printf("Address Of 'd' = %p\n", (void*)pData->ptr_d);

    // Freeing allocated memory
    if (pData)
    {
        free(pData);
        pData = NULL;
        printf("MEMORY ALLOCATED TO 'struct MyData' HAS BEEN SUCCESSFULLY FREED!!!\n\n");
    }

    return 0;
}
