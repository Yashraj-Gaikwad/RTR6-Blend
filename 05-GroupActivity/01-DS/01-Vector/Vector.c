#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int *data;
    int size;
    int capacity;
} Vector;

// Initialize the vector
void vector_init(Vector *v) {
    v->size = 0;
    v->capacity = 4;
    v->data = (int*)malloc(sizeof(int) * v->capacity);
    if (!v->data) {
        printf("Memory allocation failed!\n");
        exit(1);
    }
}

// Add an element at the end
void vector_push(Vector *v, int value) {
    if (v->size == v->capacity) {
        v->capacity *= 2;
        v->data = (int*)realloc(v->data, sizeof(int) * v->capacity);
        if (!v->data) {
            printf("Memory allocation failed!\n");
            exit(1);
        }
    }
    v->data[v->size++] = value;
}

// Remove the last element
void vector_pop(Vector *v) {
    if (v->size == 0) {
        printf("Vector is empty!\n");
        return;
    }
    v->size--;
}

// Get element at index
int vector_get(Vector *v, int index) {
    if (index < 0 || index >= v->size) {
        printf("Index out of bounds!\n");
        exit(1);
    }
    return v->data[index];
}

// Set element at index
void vector_set(Vector *v, int index, int value) {
    if (index < 0 || index >= v->size) {
        printf("Index out of bounds!\n");
        exit(1);
    }
    v->data[index] = value;
}

// Display the vector
void vector_display(Vector *v) {
    printf("Vector: ");
    for (int i = 0; i < v->size; i++) {
        printf("%d ", v->data[i]);
    }
    printf("\n");
}

// Free the vector memory
void vector_free(Vector *v) {
    free(v->data);
    v->data = NULL;
    v->size = 0;
    v->capacity = 0;
}

// Example usage
int main() {
    Vector v;
    vector_init(&v);

    vector_push(&v, 10);
    vector_push(&v, 20);
    vector_push(&v, 30);
    vector_push(&v, 40);
    vector_display(&v);

    vector_push(&v, 50); // Triggers resize
    vector_display(&v);

    printf("Element at index 2: %d\n", vector_get(&v, 2));

    vector_set(&v, 2, 99);
    vector_display(&v);

    vector_pop(&v);
    vector_display(&v);

    vector_free(&v);
    return 0;
}
