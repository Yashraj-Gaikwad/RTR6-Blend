#include <stdio.h>
#include <stdlib.h>

// Node structure
struct Node {
    int iData;
    struct Node* pPrev;
    struct Node* pNext;
};

struct Node* head = NULL;

// Function prototypes
void insertAtBeginning(int value);
void insertAtEnd(int value);
void deleteFromBeginning();
void deleteFromEnd();
void displayForward();
void displayBackward();

int main() {
    int choice, value;

    while (1) {
        printf("\n--- Doubly Linked List Menu ---\n");
        printf("1. Insert at Beginning\n");
        printf("2. Insert at End\n");
        printf("3. Delete from Beginning\n");
        printf("4. Delete from End\n");
        printf("5. Display Forward\n");
        printf("6. Display Backward\n");
        printf("7. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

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
                deleteFromBeginning();
                break;
            case 4:
                deleteFromEnd();
                break;
            case 5:
                displayForward();
                break;
            case 6:
                displayBackward();
                break;
            case 7:
                printf("Exiting...\n");
                exit(0);
            default:
                printf("Invalid choice. Please try again.\n");
        }
    }
    return 0;
}

// Insert at beginning
void insertAtBeginning(int value) {
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
	
    if (!newNode) {
        printf("Memory allocation failed!\n");
        return;
    }
    newNode->iData = value;
    newNode->pPrev = NULL;
    newNode->pNext = head;
    if (head != NULL)
        head->pPrev = newNode;
    head = newNode;
    printf("Inserted %d at the beginning.\n", value);
}

// Insert at end
void insertAtEnd(int value) {
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
    if (!newNode) {
        printf("Memory allocation failed!\n");
        return;
    }
    newNode->iData = value;
    newNode->pNext = NULL;
    if (head == NULL) {
        newNode->pPrev = NULL;
        head = newNode;
    } else {
        struct Node* temp = head;
        while (temp->pNext != NULL)
            temp = temp->pNext;
        temp->pNext = newNode;	
        newNode->pPrev = temp;
    }
    printf("Inserted %d at the end.\n", value);
}

// Delete from beginning
void deleteFromBeginning() {
    if (head == NULL) {
        printf("List is empty. Nothing to delete.\n");
        return;
    }
    struct Node* temp = head;
    head = head->pNext;
    if (head != NULL)
        head->pPrev = NULL;
    printf("Deleted %d from the beginning.\n", temp->iData);
    free(temp);
}

// Delete from end
void deleteFromEnd() {
    if (head == NULL) {
        printf("List is empty. Nothing to delete.\n");
        return;
    }
    struct Node* temp = head;
    if (temp->pNext == NULL) {
        printf("Deleted %d from the end.\n", temp->iData);
        free(temp);
        head = NULL;
        return;
    }
    while (temp->pNext != NULL)
        temp = temp->pNext;
    temp->pPrev->pNext = NULL;
    printf("Deleted %d from the end.\n", temp->iData);
    free(temp);
}

// Display forward
void displayForward() {
    if (head == NULL) {
        printf("List is empty.\n");
        return;
    }
    struct Node* temp = head;
    printf("Doubly Linked List (forward): ");
    while (temp != NULL) {
        printf("%d <-> ", temp->iData);
        temp = temp->pNext;
    }
    printf("NULL\n");
}

// Display backward
void displayBackward() {
    if (head == NULL) {
        printf("List is empty.\n");
        return;
    }
    struct Node* temp = head;
    // Go to last node
    while (temp->pNext != NULL)
        temp = temp->pNext;
    printf("Doubly Linked List (backward): ");
    while (temp != NULL) {
        printf("%d <-> ", temp->iData);
        temp = temp->pPrev;
    }
    printf("NULL\n");
}
