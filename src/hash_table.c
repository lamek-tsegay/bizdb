#include "hash_table.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint64_t djb2_hash(const char *s) {
    uint64_t h = 5381;
    unsigned char c;
    while ((c = (unsigned char)*s++)) {
        h = ((h << 5) + h) + c; // h*33 + c
    }
    return h;
}

static size_t clamp_min(size_t v, size_t minv) { return v < minv ? minv : v; }

static const size_t PRIMES[] = {
    53, 97, 193, 389, 769, 1543, 3079, 6151,
    12289, 24593, 49157, 98317, 196613, 393241,
    786433, 1572869, 3145739, 6291469
};

static size_t next_prime(size_t want) {
    for (size_t i = 0; i < sizeof(PRIMES)/sizeof(PRIMES[0]); i++) {
        if (PRIMES[i] >= want) return PRIMES[i];
    }
    return want | 1; // fallback odd
}

static Customer *customer_new(const char *email, const char *name, int shoe_size, const char *food) {
    Customer *c = (Customer*)calloc(1, sizeof(Customer));
    if (!c) return NULL;
    c->email = strdup(email ? email : "");
    c->name = strdup(name ? name : "");
    c->favorite_food = strdup(food ? food : "");
    c->shoe_size = shoe_size;
    if (!c->email || !c->name || !c->favorite_food) {
        free(c->email); free(c->name); free(c->favorite_food); free(c);
        return NULL;
    }
    return c;
}

static void customer_free(Customer *c) {
    if (!c) return;
    free(c->email);
    free(c->name);
    free(c->favorite_food);
    free(c);
}

static bool ht_rehash(HashTable *ht, size_t new_capacity) {
    new_capacity = next_prime(clamp_min(new_capacity, 53));
    Customer **new_buckets = (Customer**)calloc(new_capacity, sizeof(Customer*));
    if (!new_buckets) return false;

    for (size_t i = 0; i < ht->capacity; i++) {
        Customer *node = ht->buckets[i];
        while (node) {
            Customer *next = node->next;
            size_t idx = (size_t)(djb2_hash(node->email) % new_capacity);
            node->next = new_buckets[idx];
            new_buckets[idx] = node;
            node = next;
        }
    }
    free(ht->buckets);
    ht->buckets = new_buckets;
    ht->capacity = new_capacity;
    return true;
}

HashTable *ht_create(size_t initial_capacity) {
    HashTable *ht = (HashTable*)calloc(1, sizeof(HashTable));
    if (!ht) return NULL;

    ht->capacity = next_prime(clamp_min(initial_capacity, 53));
    ht->buckets = (Customer**)calloc(ht->capacity, sizeof(Customer*));
    if (!ht->buckets) {
        free(ht);
        return NULL;
    }
    ht->size = 0;
    return ht;
}

void ht_free(HashTable *ht) {
    if (!ht) return;
    for (size_t i = 0; i < ht->capacity; i++) {
        Customer *node = ht->buckets[i];
        while (node) {
            Customer *next = node->next;
            customer_free(node);
            node = next;
        }
    }
    free(ht->buckets);
    free(ht);
}

static bool should_grow(const HashTable *ht) {
    // grow if load factor > 0.75
    return ht->capacity > 0 && ((double)ht->size / (double)ht->capacity) > 0.75;
}

bool ht_put(HashTable *ht, const char *email, const char *name, int shoe_size, const char *favorite_food) {
    if (!ht || !email || email[0] == '\0') return false;

    size_t idx = (size_t)(djb2_hash(email) % ht->capacity);
    Customer *node = ht->buckets[idx];
    while (node) {
        if (strcmp(node->email, email) == 0) {
            // update in place
            char *new_name = strdup(name ? name : "");
            char *new_food = strdup(favorite_food ? favorite_food : "");
            if (!new_name || !new_food) { free(new_name); free(new_food); return false; }
            free(node->name);
            free(node->favorite_food);
            node->name = new_name;
            node->favorite_food = new_food;
            node->shoe_size = shoe_size;
            return true;
        }
        node = node->next;
    }

    Customer *c = customer_new(email, name, shoe_size, favorite_food);
    if (!c) return false;
    c->next = ht->buckets[idx];
    ht->buckets[idx] = c;
    ht->size++;

    if (should_grow(ht)) {
        ht_rehash(ht, ht->capacity * 2);
    }
    return true;
}

Customer *ht_get(HashTable *ht, const char *email) {
    if (!ht || !email) return NULL;
    size_t idx = (size_t)(djb2_hash(email) % ht->capacity);
    Customer *node = ht->buckets[idx];
    while (node) {
        if (strcmp(node->email, email) == 0) return node;
        node = node->next;
    }
    return NULL;
}

bool ht_delete(HashTable *ht, const char *email) {
    if (!ht || !email) return false;
    size_t idx = (size_t)(djb2_hash(email) % ht->capacity);
    Customer *node = ht->buckets[idx];
    Customer *prev = NULL;
    while (node) {
        if (strcmp(node->email, email) == 0) {
            if (prev) prev->next = node->next;
            else ht->buckets[idx] = node->next;
            customer_free(node);
            ht->size--;
            return true;
        }
        prev = node;
        node = node->next;
    }
    return false;
}

void ht_foreach(const HashTable *ht, ht_visit_fn fn, void *ctx) {
    if (!ht || !fn) return;
    for (size_t i = 0; i < ht->capacity; i++) {
        for (Customer *n = ht->buckets[i]; n; n = n->next) {
            fn(n, ctx);
        }
    }
}

double ht_load_factor(const HashTable *ht) {
    if (!ht || ht->capacity == 0) return 0.0;
    return (double)ht->size / (double)ht->capacity;
}

size_t ht_longest_chain(const HashTable *ht) {
    if (!ht) return 0;
    size_t best = 0;
    for (size_t i = 0; i < ht->capacity; i++) {
        size_t len = 0;
        for (Customer *n = ht->buckets[i]; n; n = n->next) len++;
        if (len > best) best = len;
    }
    return best;
}
