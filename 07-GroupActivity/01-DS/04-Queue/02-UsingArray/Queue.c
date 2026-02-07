#include <stdio.h>
#include <stdlib.h>

#define MAX 5  // Define the maximum size of the queue

// Global variables for queue
int queue[MAX];
int front = -1, rear = -1;

// Function to check if the queue is full
int isFull() {
    return ((rear + 1) % MAX == front);
}

// Function to check if the queue is empty
int isEmpty() {
    return (front == -1);
}

// Function to enqueue (insert) an element into the queue
void enqueue() {
    if (isFull()) {
        printf("Queue Overflow! Cannot enqueue more elements.\n");
        return;
    }
    
    int value;
    printf("Enter value to enqueue: ");
    scanf("%d", &value);

    if (isEmpty()) { // If queue is empty, initialize front and rear
        front = rear = 0;
    } else {
        rear = (rear + 1) % MAX; // Circular increment
    }
    
    queue[rear] = value;
    printf("Enqueued %d into the queue.\n", value);
}

// Function to dequeue (remove) an element from the queue
void dequeue() {
    if (isEmpty()) {
        printf("Queue Underflow! No elements to dequeue.\n");
        return;
    }

    printf("Dequeued %d from the queue.\n", queue[front]);

    if (front == rear) { // Queue becomes empty after dequeuing
        front = rear = -1;
    } else {
        front = (front + 1) % MAX; // Circular increment
    }
}

// Function to peek at the front element
void peek() {
    if (isEmpty()) {
        printf("Queue is empty!\n");
        return;
    }
    printf("Front element: %d\n", queue[front]);
}

// Function to display the queue elements
void display() {
    if (isEmpty()) {
        printf("Queue is empty!\n");
        return;
    }
    printf("Queue elements: ");
    
    int i = front;
    while (1) {
        printf("%d ", queue[i]);
        if (i == rear) break; // Stop when rear is reached
        i = (i + 1) % MAX; // Circular increment
    }
    printf("\n");
}

// Main function with menu-driven approach
int main() {
    int choice;

    while (1) {
        printf("\nQueue Operations (Menu-Driven):\n");
        printf("1. Enqueue\n2. Dequeue\n3. Peek\n4. Display\n5. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                enqueue();
                break;
            case 2:
                dequeue();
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
