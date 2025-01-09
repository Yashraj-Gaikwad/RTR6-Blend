#include <stdio.h>
#include <stdlib.h>

#define INT_SIZE sizeof(int)
#define FLOAT_SIZE sizeof(float)
#define DOUBLE_SIZE sizeof(double)
#define CHAR_SIZE sizeof(char)

int main(void)
{
    // Variable declarations
    int *ptr_iArray = NULL;
    unsigned int intArrayLength = 0;

    float *ptr_fArray = NULL;
    unsigned int floatArrayLength = 0;

    double *ptr_dArray = NULL;
    unsigned int doubleArrayLength = 0;

    char *ptr_cArray = NULL;
    unsigned int charArrayLength = 0;

    int i;

    // Integer Array
    printf("\n\n");
    printf("Enter The Number Of Elements You Want In The Integer Array: ");
    scanf("%u", &intArrayLength);

    ptr_iArray = (int *)malloc(INT_SIZE * intArrayLength);
    if (ptr_iArray == NULL)
    {
        printf("\n\nMEMORY ALLOCATION FOR INTEGER ARRAY FAILED !!! EXITING NOW...\n\n");
        exit(0);
    }
    else
    {
        printf("\n\nMEMORY ALLOCATION FOR INTEGER ARRAY SUCCEEDED !!!\n\n");
    }

    printf("Enter The %u Integer Elements To Fill Up The Integer Array:\n\n", intArrayLength);
    for (i = 0; i < intArrayLength; i++)
        scanf("%d", (ptr_iArray + i));

    // Float Array
    printf("\n\n");
    printf("Enter The Number Of Elements You Want In The 'float' Array: ");
    scanf("%u", &floatArrayLength);

    ptr_fArray = (float *)malloc(FLOAT_SIZE * floatArrayLength);
    if (ptr_fArray == NULL)
    {
        printf("\n\nMEMORY ALLOCATION FOR FLOATING-POINT ARRAY FAILED !!! EXITING NOW...\n\n");
        exit(0);
    }
    else
    {
        printf("\n\nMEMORY ALLOCATION FOR FLOATING-POINT ARRAY SUCCEEDED !!!\n\n");
    }

    printf("Enter The %u Floating-Point Elements To Fill Up The 'float' Array:\n\n", floatArrayLength);
    for (i = 0; i < floatArrayLength; i++)
        scanf("%f", (ptr_fArray + i));

    // Double Array
    printf("\n\n");
    printf("Enter The Number Of Elements You Want In The 'double' Array: ");
    scanf("%u", &doubleArrayLength);

    ptr_dArray = (double *)malloc(DOUBLE_SIZE * doubleArrayLength);
    if (ptr_dArray == NULL)
    {
        printf("\n\nMEMORY ALLOCATION FOR 'DOUBLE' ARRAY FAILED !!! EXITING NOW...\n\n");
        exit(0);
    }
    else
    {
        printf("\n\nMEMORY ALLOCATION FOR 'DOUBLE' ARRAY SUCCEEDED !!!\n\n");
    }

    printf("Enter The %u Double Elements To Fill Up The 'double' Array:\n\n", doubleArrayLength);
    for (i = 0; i < doubleArrayLength; i++)
        scanf("%lf", (ptr_dArray + i));

    // Character Array
    printf("\n\n");
    printf("Enter The Number Of Elements You Want In The Character Array: ");
    scanf("%u", &charArrayLength);

    ptr_cArray = (char *)malloc(CHAR_SIZE * charArrayLength);
    
    if (ptr_cArray == NULL)
    {
        printf("\n\nMEMORY ALLOCATION FOR CHARACTER ARRAY FAILED !!! EXITING NOW...\n\n");
        exit(0);
    }
    
    else
    {
        printf("\n\nMEMORY ALLOCATION FOR CHARACTER ARRAY SUCCEEDED !!!\n\n");
    }

   // Using getchar() to take character input, ensuring to flush the newline character from the buffer.
   printf("Enter The %u Character Elements To Fill Up The Character Array:\n", charArrayLength);
   for (i = 0; i < charArrayLength; i++)
   {
       ptr_cArray[i] = getchar(); // Use getchar() to read characters
       getchar(); // Consume the newline character
       printf("%c\n", ptr_cArray[i]);
   }

   // Displaying Arrays
   // Integer Array
   printf("\nThe Integer Array Entered By You And Consisting Of %u Elements Is As Follows:\n", intArrayLength);
   for (i = 0; i < intArrayLength; i++)
       printf("%d \t At Address: %p\n", *(ptr_iArray + i), (void*)(ptr_iArray + i));

   // Float Array
   printf("\nThe Float Array Entered By You And Consisting Of %u Elements Is As Follows:\n", floatArrayLength);
   for (i = 0; i < floatArrayLength; i++)
       printf("%f \t At Address: %p\n", *(ptr_fArray + i), (void*)(ptr_fArray + i));

   // Double Array
   printf("\nThe Double Array Entered By You And Consisting Of %u Elements Is As Follows:\n", doubleArrayLength);
   for (i = 0; i < doubleArrayLength; i++)
       printf("%lf \t At Address: %p\n", *(ptr_dArray + i), (void*)(ptr_dArray + i));

   // Character Array
   printf("\nThe Character Array Entered By You And Consisting Of %u Elements Is As Follows:\n", charArrayLength);
   for (i = 0; i < charArrayLength; i++)
       printf("%c \t At Address: %p\n", *(ptr_cArray + i), (void*)(ptr_cArray + i));

   // Freeing Memory Occupied by Arrays in Reverse Order of Allocation
   if (ptr_cArray)
   {
       free(ptr_cArray);
       ptr_cArray = NULL;
       printf("MEMORY OCCUPIED BY CHARACTER ARRAY HAS BEEN SUCCESSFULLY FREED !!!\n");
   }

   if (ptr_dArray)
   {
       free(ptr_dArray);
       ptr_dArray = NULL;
       printf("MEMORY OCCUPIED BY 'DOUBLE' ARRAY HAS BEEN SUCCESSFULLY FREED !!!\n");
   }

   if (ptr_fArray)
   {
       free(ptr_fArray);
       ptr_fArray = NULL;
       printf("MEMORY OCCUPIED BY FLOATING-POINT ARRAY HAS BEEN SUCCESSFULLY FREED !!!\n");
   }

   if (ptr_iArray)
   {
       free(ptr_iArray);
       ptr_iArray = NULL;
       printf("MEMORY OCCUPIED BY INTEGER ARRAY HAS BEEN SUCCESSFULLY FREED !!!\n");
   }

   return 0;
}
