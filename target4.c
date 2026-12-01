/**
 *
 * target4.c
 *
 * SWE2001 System Program
 *
 * The final version of the target program,
 * a bigram analyzer.
 *
 * Changes
 * - Guide for compiler to optimize better
 *   - unlikely()
 *   - restrict pointers
 *   - [[gnu::assume]] (formerly __builtin_assume())
 *   - [[gnu::nonnull]] (formerly __attribute__((nonnull)))
 *
 */

#include <assert.h>
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUCKET_COUNT 131071
#define BUFFER_SIZE 4096

#define MALLOC_ERROR "malloc(): failed to allocate memory.\n"

#define likely(x) __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)

////////// Chaining List Implementation ///////////

typedef struct BigramNode {
    char *bigram; // The bigram string
    uint64_t hash_value; // The hash value of the bigram
    size_t frequency; // The frequency of the bigram
    struct BigramNode *next;
} BigramNode;

/// @brief Search a bigram node by bigram string
/// @param head Head from the hash table
/// @param bigram A bigram to search
/// @param hash_value The hash value of the bigram
/// @return The found bigram node, or NULL if not found
[[gnu::nonnull]] BigramNode *list_find(BigramNode *restrict head, const char *restrict bigram, uint64_t hash_value);

/// @brief Insert a new bigram node into the front of the list
/// @param head Head from the hash table
/// @param bigram A bigram to insert
/// @return 1 if the bigram was inserted, 0 if it already existed
[[gnu::nonnull]] int list_insert(BigramNode **restrict head, const char *restrict bigram);

/// @brief Destroy the linked list and free memory
/// @param head Head from the hash table
void list_destroy(BigramNode *head);

//////////// Hash Table Implementation ////////////

typedef struct HashTable {
    BigramNode **buckets; // Array of pointers to BigramNode
    size_t capacity; // Number of buckets
    size_t size; // Number of bigrams stored
} HashTable;

/// @brief First version of hash function, summing ASCII values
/// @param str The input string to hash
/// @return The hash value (index) for the input string
size_t hash(const char *str);

/// @brief Initialize the hash table with a given capacity
/// @param capacity The number of buckets in the hash table
/// @return Pointer to the newly created hash table
HashTable *ht_create(size_t capacity);

/// @brief Find a bigram node in the hash table by bigram string
/// @param ht Pointer to the hash table
/// @param bigram The bigram string to search for
/// @return The found bigram node, or NULL if not found
[[gnu::nonnull]] BigramNode *ht_find(HashTable *ht, const char *bigram);

/// @brief Insert a bigram into the hash table
/// @param ht Pointer to the hash table
/// @param bigram The bigram string to insert
/// @return 1 if the bigram was inserted, 0 if it already existed
[[gnu::nonnull]] int ht_insert(HashTable *restrict ht, const char *restrict bigram);

/// @brief Destroy the hash table and free memory
/// @param ht Pointer to the hash table to destroy
void ht_destroy(HashTable *ht);

/// @brief Collect all bigram nodes from the hash table into an array
/// @param ht Pointer to the hash table
/// @param out_nodes Pointer to an array of BigramNode pointers to be filled
/// @return The number of bigram nodes collected
[[gnu::nonnull]] size_t ht_collect(HashTable *restrict ht, BigramNode ***restrict out_nodes);

//////////////// Other functions /////////////////

/// @brief Read the entire content of a file into a dynamically allocated buffer
/// @param fp Pointer to the file to read from
/// @param out_size Pointer to a variable to store the size of the read content
/// @return Pointer to the dynamically allocated buffer containing the file content
[[gnu::nonnull]] char *read_all(FILE *fp, size_t *out_size);

/// @brief Preprocess the input text by removing invalid characters and normalizing whitespace
/// @param text Pointer to the text to preprocess (in-place modification)
void preprocess_text(char *text);

/// @brief Analyze the preprocessed text to extract bigrams and store them in the hash table
/// @param ht Pointer to the hash table
/// @param text Pointer to the preprocessed text
[[gnu::nonnull]] void analyze_text(HashTable *ht, char *text);

/// @brief Compare two bigram nodes by frequency and alphabetical order
/// @param a Pointer to the first bigram node
/// @param b Pointer to the second bigram node
/// @return -1 if a < b, 1 if a > b, 0 if a == b
[[gnu::nonnull]] int compare_bigrams(const void *restrict a, const void *restrict b);

/// @brief Sort bigrams by frequency descending, alphabetical ascending
/// @param nodes An array of pointers to BigramNode to be sorted
/// @param count The number of bigram nodes in the array
void sort_bigrams(BigramNode **nodes, size_t count);

/// @brief Print the bigrams and their frequencies to the specified output file
/// @param out Pointer to the output file stream
/// @param nodes An array of bigrams to print
/// @param count The number of bigram nodes in the array
[[gnu::nonnull]] void print_bigrams(FILE *out, BigramNode **nodes, size_t count);

////////////////// The main function //////////////////

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [input_file]\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *input_file = (argc == 1) ? "input.txt" : argv[1];
    FILE *fp = fopen(input_file, "r");

    if (unlikely(fp == NULL)) {
        fprintf(stderr, "Failed to open file: %s\n", input_file);
        return EXIT_FAILURE;
    }

    size_t text_size = 0;
    char *text = read_all(fp, &text_size);
    fclose(fp);

    preprocess_text(text);

    HashTable *ht = ht_create(BUCKET_COUNT);
    analyze_text(ht, text);

    BigramNode **nodes = NULL;
    size_t node_count = ht_collect(ht, &nodes);
    size_t total_bigrams = 0;
    for (size_t i = 0; i < node_count; i++) {
        total_bigrams += nodes[i]->frequency;
    }

    sort_bigrams(nodes, node_count);

    FILE *ofp = fopen("output.txt", "w");
    print_bigrams(ofp, nodes, node_count);
    fclose(ofp);

    printf("Input size: %zu bytes\n", text_size);
    printf("Unique bigrams: %zu\n", node_count);
    printf("Total bigrams: %zu\n", total_bigrams);

    return 0;
}

///////////// Function Implementations /////////////

BigramNode *list_find(BigramNode *restrict head, const char *restrict bigram, uint64_t hash_value) {
    for (BigramNode *node = head; node != NULL; node = node->next) {
        if (node->hash_value == hash_value && strcmp(node->bigram, bigram) == 0) {
            return node;
        }
    }
    return NULL;
}

int list_insert(BigramNode **restrict head, const char *restrict bigram) {
    // 1. If already exists
    uint64_t hash_value = hash(bigram);
    BigramNode *existing_node = list_find(*head, bigram, hash_value);
    if (existing_node != NULL) {
        existing_node->frequency++;
        return 0; // Not inserted
    }

    // 2. A new bigram
    BigramNode *new_node = malloc(sizeof(*new_node));
    if (unlikely(new_node == NULL))
        goto error;

    int len = strlen(bigram);
    new_node->bigram = malloc(len + 1);
    if (unlikely(new_node->bigram == NULL)) {
        free(new_node);
        goto error;
    }
    memcpy(new_node->bigram, bigram, len + 1);
    new_node->hash_value = hash_value;

    new_node->frequency = 1;
    new_node->next = *head;
    *head = new_node;

    return 1; // Inserted

error:
    fprintf(stderr, MALLOC_ERROR);
    exit(EXIT_FAILURE);
}

void list_destroy(BigramNode *head) {
    while (head != NULL) {
        BigramNode *next = head->next;
        free(head->bigram);
        free(head);
        head = next;
    }
}

size_t hash(const char *str) {
    uint32_t h = 2166136261u; // FNV-1a 32-bit offset basis
    while (*str) {
        h ^= (uint8_t)*str++;
        h *= 16777619u; // FNV-1a prime
    }

    h = (h >> 12) ^ (h >> 24) ^ h; // Mix bits to reduce collisions

    return h;
}

HashTable *ht_create(size_t capacity) {
    assert(capacity > 0);
    [[gnu::assume(capacity > 0)]];

    HashTable *ht = malloc(sizeof(*ht));
    if (unlikely(ht == NULL)) {
        fprintf(stderr, MALLOC_ERROR);
        exit(EXIT_FAILURE);
    }
    ht->capacity = capacity;
    ht->size = 0;
    ht->buckets = calloc(capacity, sizeof(*ht->buckets));
    if (unlikely(ht->buckets == NULL)) {
        fprintf(stderr, "calloc(): failed to allocate memory.\n");
        free(ht);
        exit(EXIT_FAILURE);
    }

    return ht;
}

BigramNode *ht_find(HashTable *ht, const char *bigram) {
    assert(ht != NULL && bigram != NULL);
    assert(ht->buckets != NULL && ht->capacity > 0);
    [[gnu::assume(ht->buckets != NULL)]];
    [[gnu::assume(ht->capacity > 0)]];

    size_t hash_value = hash(bigram);
    size_t index = hash_value % ht->capacity;
    return list_find(ht->buckets[index], bigram, hash_value);
}

int ht_insert(HashTable *restrict ht, const char *restrict bigram) {
    assert(ht != NULL && bigram != NULL);
    assert(ht->buckets != NULL && ht->capacity > 0);
    [[gnu::assume(ht->buckets != NULL)]];
    [[gnu::assume(ht->capacity > 0)]];

    size_t index = hash(bigram) % ht->capacity;
    int inserted = list_insert(&ht->buckets[index], bigram);
    if (inserted)
        ht->size++;

    return inserted;
}

void ht_destroy(HashTable *ht) {
    if (unlikely(ht == NULL)) // Unlikely in this assignment
        return;

    for (size_t i = 0; i < ht->capacity; i++)
        list_destroy(ht->buckets[i]);

    free(ht->buckets);
    free(ht);
}

size_t ht_collect(HashTable *restrict ht, BigramNode ***restrict out_nodes) {
    assert(ht != NULL && out_nodes != NULL);
    assert(ht->buckets != NULL);
    [[gnu::assume(ht->buckets != NULL)]];
    [[gnu::assume(ht->capacity > 0)]];

    *out_nodes = NULL;
    if (unlikely(ht->size == 0))
        return 0;

    BigramNode **nodes = malloc(ht->size * sizeof(*nodes));
    if (unlikely(nodes == NULL)) {
        fprintf(stderr, MALLOC_ERROR);
        exit(EXIT_FAILURE);
    }

    size_t count = 0;
    for (size_t i = 0; i < ht->capacity; i++) {
        BigramNode *node = ht->buckets[i];
        while (node != NULL) {
            nodes[count++] = node;
            node = node->next;
        }
    }

    *out_nodes = nodes;
    return count;
}

/////////////////////////////////

char *read_all(FILE *fp, size_t *out_size) {
    assert(fp != NULL && out_size != NULL);

    *out_size = 0;

    if (unlikely(fseek(fp, 0, SEEK_END) != 0))
        goto error;

    long file_size = ftell(fp);
    if (unlikely(file_size < 0))
        goto error;

    if (unlikely(fseek(fp, 0, SEEK_SET) != 0))
        goto error;

    size_t size = (size_t)file_size;
    char *buffer = malloc(size + 1);
    if (unlikely(buffer == NULL)) {
        fprintf(stderr, MALLOC_ERROR);
        exit(EXIT_FAILURE);
    }

    *out_size = fread(buffer, 1, size, fp);
    buffer[*out_size] = '\0';
    return buffer;

error:
    fprintf(stderr, "fseek()/ftell() failed.\n");
    exit(EXIT_FAILURE);
}

void preprocess_text(char *text) {
    if (unlikely(text == NULL))
        return;

    size_t read_idx = 0;
    size_t write_idx = 0;

    bool pending_space = false;

    while (text[read_idx] != '\0') {
        unsigned char c = text[read_idx++];

        if (isspace(c)) {
            if (write_idx > 0)
                pending_space = true; // Need to write a space

            continue;
        }

        // Short-circuit evaluation applied
        bool is_valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == '\'');
        if (!is_valid)
            continue;

        if (pending_space) {
            text[write_idx++] = ' ';
            pending_space = false;
        }

        text[write_idx++] = tolower(c);
    }
    text[write_idx] = '\0';
}

void analyze_text(HashTable *ht, char *text) {
    assert(ht != NULL && text != NULL);

    char *cursor = text;
    char *prev = NULL;

    while (*cursor != '\0') {
        while (*cursor == ' ')
            cursor++; // Skip leading spaces

        if (*cursor == '\0')
            break;

        char *current = cursor;

        while (*cursor != ' ' && *cursor != '\0')
            cursor++; // Move to the end of the current word

        if (*cursor == ' ')
            *cursor++ = '\0';

        if (prev != NULL) {
            size_t prev_len = strlen(prev);
            size_t current_len = strlen(current);

            size_t bigram_len = prev_len + 1 + current_len;
            char *bigram = malloc(bigram_len + 1);
            if (unlikely(bigram == NULL)) {
                fprintf(stderr, MALLOC_ERROR);
                exit(EXIT_FAILURE);
            }

            memcpy(bigram, prev, prev_len);
            bigram[prev_len] = ' ';
            memcpy(bigram + prev_len + 1, current, current_len);
            bigram[bigram_len] = '\0';

            ht_insert(ht, bigram);
            free(bigram);
        }
        prev = current;
    }
}

int compare_bigrams(const void *restrict a, const void *restrict b) {
    const BigramNode *left = *(const BigramNode *const *)a;
    const BigramNode *right = *(const BigramNode *const *)b;

    if (left->frequency > right->frequency)
        return -1;

    if (left->frequency < right->frequency)
        return 1;

    return strcmp(left->bigram, right->bigram);
}

void sort_bigrams(BigramNode **nodes, size_t count) {
    // Using quicksort
    qsort(nodes, count, sizeof(*nodes), compare_bigrams);
}

void print_bigrams(FILE *out, BigramNode **nodes, size_t count) {
    assert(out != NULL && nodes != NULL);

    for (size_t i = 0; i < count; i++) {
        fprintf(out, "%s: %zu\n", nodes[i]->bigram, nodes[i]->frequency);
    }
}
