#ifndef BIZDB_HASH_TABLE_H
#define BIZDB_HASH_TABLE_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Customer {
    char *email;
    char *name;
    int shoe_size;
    char *favorite_food;
    struct Customer *next;   // separate chaining
} Customer;

typedef struct HashTable {
    size_t capacity;   // number of buckets
    size_t size;       // number of entries
    Customer **buckets;
} HashTable;

HashTable *ht_create(size_t initial_capacity);
void ht_free(HashTable *ht);

bool ht_put(HashTable *ht, const char *email, const char *name, int shoe_size, const char *favorite_food);
Customer *ht_get(HashTable *ht, const char *email);
bool ht_delete(HashTable *ht, const char *email);

typedef void (*ht_visit_fn)(const Customer *c, void *ctx);
void ht_foreach(const HashTable *ht, ht_visit_fn fn, void *ctx);

double ht_load_factor(const HashTable *ht);
size_t ht_longest_chain(const HashTable *ht);

#ifdef __cplusplus
}
#endif
#endif
