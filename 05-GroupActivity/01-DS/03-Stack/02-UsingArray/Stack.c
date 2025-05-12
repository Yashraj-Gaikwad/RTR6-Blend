#include <stdio.h>
#include <stdlib.h>

#define MAX 100  // Maximum size of the stack

// Global variables for stack
int stack[MAX];
int top = -1;  // Stack is initially empty

// Function to push an element onto the stack
void push() {
    if (top == MAX - 1) {
        printf("Stack Overflow! Cannot push more elements.\n");
        return;
    }
    int value;
    printf("Enter value to push: ");
    scanf("%d", &value);
    top++;
    stack[top] = value;
    printf("Pushed %d onto the stack.\n", value);
}

// Function to pop an element from the stack
void pop() {
    if (top == -1) {
        printf("Stack Underflow! No elements to pop.\n");
        return;
    }
    printf("Popped %d from the stack.\n", stack[top]);
    top--;
}

// Function to display the top element (peek)
void peek() {
    if (top == -1) {
        printf("Stack is empty!\n");
        return;
    }
    printf("Top element: %d\n", stack[top]);
}

// Function to display the entire stack
void display() {
    if (top == -1) {
        printf("Stack is empty!\n");
        return;
    }
    printf("Stack elements:\n");
    for (int i = top; i >= 0; i--) {
        printf("%d\n", stack[i]);
    }
}

// Main function with menu-driven approach
int main() {
    int choice;

    while (1) {
        printf("\nStack Operations (Menu-Driven):\n");
        printf("1. Push\n2. Pop\n3. Peek\n4. Display\n5. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                push();
                break;
            case 2:
                pop();
                break;
            case 3:
                peek();
                break;
            case 4:
                display();
                break;
            case 5:
                printf("Exiting program...\n");
                exit(0);
            default:
                printf("Invalid choice! Please enter a number between 1-5.\n");
        }
    }
    return 0;
}
