// Header Files
#include <stdio.h>
#include <stdlib.h>

void test(void);

// Client Function
int main(void)
{
    test();

    return (EXIT_SUCCESS);
}

void test(void)
{
    // Step 1: Allocate Array of 5 integers
    int* p_array = NULL;
    int size = 5;

    p_array = (int*)malloc(size * sizeof(int));
    if(NULL == p_array)
    {
        puts("out of memory");
        exit(EXIT_FAILURE);
    }

    // Step 2: Fill out the array of 5 integers
    int i;
    for(i = 0; i < size; ++i)
    {
        p_array[i] = (i+1) * 10;
    }

    // Step 3: Show the array of 5 integers
    for(i = 0; i < size; ++i)
    {
        printf("p_array[%d]:%d \n", i, p_array[i]);
    }

    // Step 4: Resize array to hold 12 integers
    int new_dimension_of_array = 12;
    int new_size_in_bytes = new_dimension_of_array * sizeof(int);
    int* p_resized_block = NULL;

    // Step 5: Resize exisiting array to hold 12 integers
    // In terms of bytes: previous block of 20 bytes
    // is now resized to 60 bytes
    p_resized_block = (int*)realloc(p_array, new_size_in_bytes);

    if(NULL == p_resized_block)
    {
        puts("error in resizing");

        exit(EXIT_FAILURE);
    }
    p_array = NULL;
    
    // Step 6: Show the resized array
    for(i = 0; i < new_dimension_of_array; ++i)
    {
        printf("p_resized_block[%d]:%d \n", i, p_resized_block[i]);
    }

    // Step 7: Populate the new elements
    for(i = 5; i < new_dimension_of_array; ++i)
    {
        p_resized_block[i] = (i+1) * 10;
    }

    // Step 8: Print the new elements
    for(i = 5; i < new_dimension_of_array; ++i)
    {
        printf("p_resized_block[%d]:%d \n", i, p_resized_block[i]);
    }

    // Step 9: Free the resized array
    free(p_resized_block);
    p_resized_block = NULL;

}
