#ifndef BIZDB_CUSTOMER_DB_H
#define BIZDB_CUSTOMER_DB_H

#include <stddef.h>
#include <stdbool.h>
#include "hash_table.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DbStats {
    size_t entries;
    size_t buckets;
    double load_factor;
    size_t longest_chain;
} DbStats;

HashTable *db_open(size_t initial_capacity);
void db_close(HashTable *db);

bool db_load_tsv(HashTable *db, const char *path);
bool db_save_tsv(const HashTable *db, const char *path);

DbStats db_stats(const HashTable *db);

// Search utilities
typedef bool (*db_predicate_fn)(const Customer *c, void *ctx);
size_t db_filter(const HashTable *db, db_predicate_fn pred, void *ctx,
                 Customer **out, size_t out_cap);

// "ML-ish": recommend similar customers based on simple similarity score
// Returns number written to out (up to out_cap), in descending similarity.
size_t db_recommend(const HashTable *db, const char *email, size_t k,
                    Customer **out, size_t out_cap);

#ifdef __cplusplus
}
#endif
#endif
