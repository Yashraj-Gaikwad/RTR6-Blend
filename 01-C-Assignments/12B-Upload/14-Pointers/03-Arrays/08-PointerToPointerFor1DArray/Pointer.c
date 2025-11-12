#include <stdio.h>
#include <stdlib.h>

void MyAlloc(int **ptr, unsigned int numberOfElements);

int main(void)
{
    // Variable declarations
    int *piArray = NULL;
    unsigned int num_elements;
    int i;

    // Code
    printf("\n\n");
    printf("How Many Elements Do You Want In The Integer Array?\n\n");
    scanf("%u", &num_elements);

    printf("\n\n");
    MyAlloc(&piArray, num_elements);

    printf("Enter %u Elements To Fill Up Your Integer Array:\n\n", num_elements);
    for (i = 0; i < num_elements; i++)
        scanf("%d", &piArray[i]);

    printf("\n\nThe %u Elements Entered By You In The Integer Array:\n\n", num_elements);
    for (i = 0; i < num_elements; i++)
        printf("%d\n", piArray[i]); // Changed %u to %d for signed integer output

    printf("\n\n");
    
    if (piArray)
    {
        free(piArray);
        piArray = NULL;
        printf("Memory Allocated Has Now Been Successfully Freed!!!\n\n");
    }

    return 0;
}

void MyAlloc(int **ptr, unsigned int numberOfElements)
{
    // Allocate memory for the integer array
    *ptr = (int *)malloc(numberOfElements * sizeof(int));
    
    if (*ptr == NULL)
    {
        printf("Could Not Allocate Memory!!! Exiting Now...\n\n");
        exit(0);
    }
    
    printf("MyAlloc() Has Successfully Allocated %lu Bytes For Integer Array!!!\n\n", 
           (unsigned long)(numberOfElements * sizeof(int)));
}
