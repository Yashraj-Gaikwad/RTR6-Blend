#include <stdio.h>
#include <stdlib.h> // Contains prototypes of malloc() and free()

int main(void)
{
    // Variable declarations
    int *ptr_iArray = NULL; // Initialize pointer to NULL to avoid garbage values
    unsigned int intArrayLength = 0;
    int i;

    // Code
    printf("\n\n");
    printf("Enter The Number Of Elements You Want In Your Integer Array: ");
    scanf("%u", &intArrayLength);

    // Allocating memory for the integer array
    ptr_iArray = (int *)malloc(sizeof(int) * intArrayLength);
    
    // Check if memory allocation was successful
    if (ptr_iArray == NULL)
    {
        printf("\n\nMEMORY ALLOCATION FOR INTEGER ARRAY HAS FAILED !!! EXITING NOW...\n\n");
        exit(0);
    }
    
    printf("\n\nMEMORY ALLOCATION FOR INTEGER ARRAY HAS SUCCEEDED !!!\n");
    printf("MEMORY ADDRESSES FROM %p TO %p HAVE BEEN ALLOCATED TO INTEGER ARRAY!!!\n\n", 
           ptr_iArray, (ptr_iArray + (intArrayLength - 1)));

    printf("Enter %u Elements For The Integer Array:\n\n", intArrayLength);
    for (i = 0; i < intArrayLength; i++)
        scanf("%d", (ptr_iArray + i));

    printf("\n\nThe Integer Array Entered By You, Consisting Of %u Elements:\n\n", intArrayLength);
    for (i = 0; i < intArrayLength; i++)
    {
        printf("ptr_iArray[%d] = %d \t At Address &ptr_iArray[%d] %p\n", 
               i, ptr_iArray[i], i, (void*)&ptr_iArray[i]);
    }

    printf("\n\n");
    for (i = 0; i < intArrayLength; i++)
    {
        printf("*(ptr_iArray + %d) = %d \t At Address (ptr_iArray + %d) %p\n", 
               i, *(ptr_iArray + i), i, (void*)(ptr_iArray + i));
    }

    // Check if memory is still allocated by checking validity of base address 'ptr_iArray'
    if (ptr_iArray)
    {
        free(ptr_iArray); // Free the allocated memory
        ptr_iArray = NULL; // Re-initialize pointer to NULL

        printf("\n\nMEMORY ALLOCATED FOR INTEGER ARRAY HAS BEEN SUCCESSFULLY FREED !!!\n\n");
    }

    return 0;
}
