#include <stdio.h>
#include <stdlib.h>

// Node structure for the singly linked list
struct Node {
    int data;              // Data part of the node
    struct Node* next;     // Pointer to the next node
};

struct Node* pHead = NULL;  // Head pointer to the start of the list

// Function prototypes
void insertAtBeginning(int value);
void insertAtEnd(int value);
void insertAtPosition(int value, int position);
void deleteFromBeginning();
void deleteFromEnd();
void deleteFromPosition(int position);
void display();

int main() {
    int choice, value, position;

    while (1) {
        // Display menu
        printf("\n--- Singly Linked List Menu ---\n");
        printf("1. Insert at Beginning\n");
        printf("2. Insert at End\n");
        printf("3. Insert at Position\n");
        printf("4. Delete from Beginning\n");
        printf("5. Delete from End\n");
        printf("6. Delete from Position\n");
        printf("7. Display\n");
        printf("8. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        // Perform operation based on user choice
        switch (choice) {
            case 1:
                printf("Enter value to insert at beginning: ");
                scanf("%d", &value);
                insertAtBeginning(value);
                break;
            case 2:
                printf("Enter value to insert at end: ");
                scanf("%d", &value);
                insertAtEnd(value);
                break;
            case 3:
                printf("Enter value to insert: ");
                scanf("%d", &value);
                printf("Enter position (starting from 1): ");
                scanf("%d", &position);
                insertAtPosition(value, position);
                break;
            case 4:
                deleteFromBeginning();
                break;
            case 5:
                deleteFromEnd();
                break;
            case 6:
                printf("Enter position to delete (starting from 1): ");
                scanf("%d", &position);
                deleteFromPosition(position);
                break;
            case 7:
                display();
                break;
            case 8:
                printf("Exiting...\n");
                exit(0); // Exit the program
            default:
                printf("Invalid choice. Please try again.\n");
        }
    }
    return 0;
}

// Insert a new node at the beginning of the list
void insertAtBeginning(int value) {
    struct Node* pNewNode = (struct Node*)malloc(sizeof(struct Node));
    if (!pNewNode) {
        printf("Memory allocation failed!\n");
        return;
    }
    pNewNode->data = value;
    pNewNode->next = pHead;
    pHead = pNewNode;
    printf("Inserted %d at the beginning.\n", value);
}

// Insert a new node at the end of the list
void insertAtEnd(int value) {
    struct Node* pNewNode = (struct Node*)malloc(sizeof(struct Node));
    if (!pNewNode) {
        printf("Memory allocation failed!\n");
        return;
    }
    pNewNode->data = value;
    pNewNode->next = NULL;
    if (pHead == NULL) {
        pHead = pNewNode;
    } else {
        struct Node* temp = pHead;
        while (temp->next != NULL)
            temp = temp->next;
        temp->next = pNewNode;
    }
    printf("Inserted %d at the end.\n", value);
}

// Insert a new node at a given position (1-based index)
void insertAtPosition(int value, int position) {
    if (position < 1) {
        printf("Invalid position!\n");
        return;
    }
    if (position == 1) {
        insertAtBeginning(value);
        return;
    }
    struct Node* pNewNode = (struct Node*)malloc(sizeof(struct Node));
    if (!pNewNode) {
        printf("Memory allocation failed!\n");
        return;
    }
    pNewNode->data = value;
    struct Node* temp = pHead;
    // Traverse to node before the desired position
    for (int i = 1; temp != NULL && i < position - 1; i++)
        temp = temp->next;
    if (temp == NULL) {
        printf("Position out of bounds!\n");
        free(pNewNode);
        return;
    }
    pNewNode->next = temp->next;
    temp->next = pNewNode;
    printf("Inserted %d at position %d.\n", value, position);
}

// Delete a node from the beginning of the list
void deleteFromBeginning() {
    if (pHead == NULL) {
        printf("List is empty. Nothing to delete.\n");
        return;
    }
    struct Node* temp = pHead;
    pHead = pHead->next;
    printf("Deleted %d from the beginning.\n", temp->data);
    free(temp);
}

// Delete a node from the end of the list
void deleteFromEnd() {
    if (pHead == NULL) {
        printf("List is empty. Nothing to delete.\n");
        return;
    }
    if (pHead->next == NULL) {
        printf("Deleted %d from the end.\n", pHead->data);
        free(pHead);
        pHead = NULL;
        return;
    }
    struct Node* temp = pHead;
    while (temp->next->next != NULL)
        temp = temp->next;
    printf("Deleted %d from the end.\n", temp->next->data);
    free(temp->next);
    temp->next = NULL;
}

// Delete a node from a given position (1-based index)
void deleteFromPosition(int position) {
    if (pHead == NULL) {
        printf("List is empty. Nothing to delete.\n");
        return;
    }
    if (position < 1) {
        printf("Invalid position!\n");
        return;
    }
    if (position == 1) {
        deleteFromBeginning();
        return;
    }
    struct Node* temp = pHead;
    // Traverse to node before the one to delete
    for (int i = 1; temp != NULL && i < position - 1; i++)
        temp = temp->next;
    if (temp == NULL || temp->next == NULL) {
        printf("Position out of bounds!\n");
        return;
    }
    struct Node* nodeToDelete = temp->next;
    temp->next = nodeToDelete->next;
    printf("Deleted %d from position %d.\n", nodeToDelete->data, position);
    free(nodeToDelete);
}

// Display the entire linked list
void display() {
    if (pHead == NULL) {
        printf("List is empty.\n");
        return;
    }
    struct Node* temp = pHead;
    printf("Linked List: ");
    while (temp != NULL) {
        printf("%d -> ", temp->data);
        temp = temp->next;
    }
    printf("NULL\n");
}
