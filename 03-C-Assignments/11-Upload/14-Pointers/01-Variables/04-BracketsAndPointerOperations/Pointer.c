#include <stdio.h>

int main(void) {
    // Variable declarations
    int num;
    int *ptr = NULL; // Fixed initialization of pointer
    int ans;

    // Code
    num = 5; // Assigning a value to num
    ptr = &num; // ptr holds the address of num

    printf("\n\n");
    printf("****** INITIAL VALUES ******\n");
    printf("Value of num        : %d\n", num);
    printf("Address of num      : %p\n", (void*)&num);
    printf("Value at address of num : %d\n", *(&num));
    printf("Value of ptr        : %p\n", (void*)ptr);
    printf("Value pointed to by ptr: %d\n", *ptr);

    printf("\n\n");

    // Add 10 to 'ptr' which is the address of 'num'
    // Hence, 10 will be added to the address of 'num' and the resultant address will be displayed
    printf("Answer Of (ptr + 10) = %p\n", (void*)(ptr + 10));

    // Add 10 to 'ptr' which is the address of 'num' and give value at the new address
    // Hence, 10 will be added to the address of 'num' and the value at resultant address will be displayed
    printf("Answer Of *(ptr + 10) = %d\n", *(ptr + 10)); // This may lead to undefined behavior

    // Add 10 to '*ptr' which is the value at address of 'num' (i.e.: 'num' = 5) and give new value without any change in any address
    // Hence, 10 will be added to '*ptr' (num = 5) and the resultant value will be given (*ptr + 10) = (num + 10) = (5 + 10) = 15
    printf("Answer Of (*ptr + 10) = %d\n", (*ptr + 10));

    // Associativity of * (value at address) and ++ and -- operators is from right to left

    // Pre-increment *ptr
    ++*ptr; // *ptr is pre-incremented ... *ptr was 5 ... now it's 6
    printf("Answer Of ++*ptr : %d\n", *ptr); // Brackets not necessary for pre-increment

    // Post-incrementing address ptr
    ptr++; // Move ptr to point to the next integer (undefined behavior if not allocated)
    
    // Displaying value at new address after post-incrementing ptr
    printf("Answer Of *ptr after ptr++ : %d\n", *ptr); // This may lead to undefined behavior

    // Correct method of post-incrementing a value using pointer
    ptr = &num; // Resetting ptr to point back to num
    (*ptr)++;   // Incrementing the value pointed by ptr (num becomes 7)
    
    printf("Answer Of (*ptr)++ : %d\n", *ptr); // Brackets are necessary for post-increment

    return 0;
}
