#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 100

typedef struct Entry {
    char* key;
    int value;
    struct Entry* next;
} Entry;

typedef struct {
    Entry* buckets[TABLE_SIZE];
} Map;

// Simple hash function for strings
unsigned int hash(const char* key) {
    unsigned int hash = 0;
    while (*key)
        hash = (hash * 31) + *key++;
    return hash % TABLE_SIZE;
}

// Initialize the map
void map_init(Map* map) {
    for (int i = 0; i < TABLE_SIZE; i++)
        map->buckets[i] = NULL;
}

// Insert or update a key-value pair
void map_put(Map* map, const char* key, int value) {
    unsigned int idx = hash(key);
    Entry* curr = map->buckets[idx];
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            curr->value = value; // Update
            return;
        }
        curr = curr->next;
    }
    // Not found, insert new
    Entry* new_entry = (Entry*)malloc(sizeof(Entry));
    new_entry->key = strdup(key);
    new_entry->value = value;
    new_entry->next = map->buckets[idx];
    map->buckets[idx] = new_entry;
}

// Get value by key, returns 1 if found, 0 otherwise
int map_get(Map* map, const char* key, int* value) {
    unsigned int idx = hash(key);
    Entry* curr = map->buckets[idx];
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            *value = curr->value;
            return 1;
        }
        curr = curr->next;
    }
    return 0; // Not found
}

// Remove a key-value pair
void map_remove(Map* map, const char* key) {
    unsigned int idx = hash(key);
    Entry* curr = map->buckets[idx];
    Entry* prev = NULL;
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            if (prev)
                prev->next = curr->next;
            else
                map->buckets[idx] = curr->next;
            free(curr->key);
            free(curr);
            printf("Key '%s' removed.\n", key);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    printf("Key '%s' not found.\n", key);
}

// Display all key-value pairs
void map_display(Map* map) {
    printf("Map contents:\n");
    for (int i = 0; i < TABLE_SIZE; i++) {
        Entry* curr = map->buckets[i];
        while (curr) {
            printf("  %s: %d\n", curr->key, curr->value);
            curr = curr->next;
        }
    }
}

// Free all memory
void map_free(Map* map) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        Entry* curr = map->buckets[i];
        while (curr) {
            Entry* temp = curr;
            curr = curr->next;
            free(temp->key);
            free(temp);
        }
    }
}

// Example usage
int main() {
    Map map;
    map_init(&map);

    map_put(&map, "apple", 5);
    map_put(&map, "banana", 10);
    map_put(&map, "orange", 7);

    map_display(&map);

    int value;
    if (map_get(&map, "banana", &value))
        printf("Value for 'banana': %d\n", value);
    else
        printf("'banana' not found\n");

    map_remove(&map, "apple");
    map_display(&map);

    map_free(&map);
    return 0;
}
