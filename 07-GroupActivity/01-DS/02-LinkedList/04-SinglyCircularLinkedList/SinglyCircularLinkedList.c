#include <stdio.h>
#include <stdlib.h>

// Node structure
struct Node {
    int data;
    struct Node* next;
};

struct Node* pHead = NULL;

// Function declarations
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
        printf("\n--- Circular Singly Linked List Menu ---\n");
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
                exit(0);
            default:
                printf("Invalid choice. Try again.\n");
        }
    }
    return 0;
}

// Insert at beginning
void insertAtBeginning(int value) {
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
    newNode->data = value;

    if (pHead == NULL) {
        newNode->next = newNode;
        pHead = newNode;
    } else {
        struct Node* temp = pHead;
        while (temp->next != pHead) {
            temp = temp->next;
        }
        newNode->next = pHead;
        temp->next = newNode;
        pHead = newNode;
    }
    printf("Inserted %d at beginning.\n", value);
}

// Insert at end
void insertAtEnd(int value) {
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
    newNode->data = value;

    if (pHead == NULL) {
        newNode->next = newNode;
        pHead = newNode;
    } else {
        struct Node* temp = pHead;
        while (temp->next != pHead) {
            temp = temp->next;
        }
        temp->next = newNode;
        newNode->next = pHead;
    }
    printf("Inserted %d at end.\n", value);
}

// Insert at specific position
void insertAtPosition(int value, int position) {
    if (position < 1) {
        printf("Invalid position!\n");
        return;
    }
    if (position == 1) {
        insertAtBeginning(value);
        return;
    }

    struct Node* temp = pHead;
    int count = 1;
    while (count < position - 1 && temp->next != pHead) {
        temp = temp->next;
        count++;
    }
    if (count != position - 1) {
        printf("Position out of bounds!\n");
        return;
    }

    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
    newNode->data = value;
    newNode->next = temp->next;
    temp->next = newNode;

    printf("Inserted %d at position %d.\n", value, position);
}

// Delete from beginning
void deleteFromBeginning() {
    if (pHead == NULL) {
        printf("List is empty.\n");
        return;
    }

    if (pHead->next == pHead) {
        printf("Deleted %d from beginning.\n", pHead->data);
        free(pHead);
        pHead = NULL;
        return;
    }

    struct Node* temp = pHead;
    while (temp->next != pHead)
        temp = temp->next;

    struct Node* toDelete = pHead;
    temp->next = pHead->next;
    pHead = pHead->next;
    printf("Deleted %d from beginning.\n", toDelete->data);
    free(toDelete);
}

// Delete from end
void deleteFromEnd() {
    if (pHead == NULL) {
        printf("List is empty.\n");
        return;
    }

    if (pHead->next == pHead) {
        printf("Deleted %d from end.\n", pHead->data);
        free(pHead);
        pHead = NULL;
        return;
    }

    struct Node* temp = pHead;
    while (temp->next->next != pHead)
        temp = temp->next;

    struct Node* toDelete = temp->next;
    temp->next = pHead;
    printf("Deleted %d from end.\n", toDelete->data);
    free(toDelete);
}

// Delete from position
void deleteFromPosition(int position) {
    if (pHead == NULL) {
        printf("List is empty.\n");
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
    int count = 1;

    while (count < position - 1 && temp->next != pHead) {
        temp = temp->next;
        count++;
    }

    if (temp->next == pHead || count != position - 1) {
        printf("Position out of bounds!\n");
        return;
    }

    struct Node* toDelete = temp->next;
    temp->next = toDelete->next;
    printf("Deleted %d from position %d.\n", toDelete->data, position);
    free(toDelete);
}

// Display the list
void display() {
    if (pHead == NULL) {
        printf("List is empty.\n");
        return;
    }

    struct Node* temp = pHead;
    printf("Circular List: ");
    do {
        printf("%d -> ", temp->data);
        temp = temp->next;
    } while (temp != pHead);
    printf("(back to head)\n");
}
