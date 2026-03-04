#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "customer_db.h"

static void test_put_get_delete(void) {
    HashTable *db = db_open(53);
    assert(db);

    assert(ht_put(db, "alice@example.com", "Alice", 8, "pizza"));
    assert(ht_put(db, "bob@example.com", "Bob", 10, "burgers"));

    Customer *a = ht_get(db, "alice@example.com");
    assert(a);
    assert(strcmp(a->name, "Alice") == 0);
    assert(a->shoe_size == 8);

    // overwrite
    assert(ht_put(db, "alice@example.com", "Alice New", 9, "sushi"));
    a = ht_get(db, "alice@example.com");
    assert(a);
    assert(strcmp(a->name, "Alice New") == 0);
    assert(strcmp(a->favorite_food, "sushi") == 0);
    assert(a->shoe_size == 9);

    // delete
    assert(ht_delete(db, "alice@example.com"));
    assert(ht_get(db, "alice@example.com") == NULL);
    assert(!ht_delete(db, "alice@example.com"));

    db_close(db);
}

static void test_resize(void) {
    HashTable *db = db_open(53);
    assert(db);

    // insert enough to trigger resize (>0.75 load factor)
    char email[64], name[64], food[64];
    for (int i = 0; i < 200; i++) {
        snprintf(email, sizeof(email), "user%d@example.com", i);
        snprintf(name, sizeof(name), "User%d", i);
        snprintf(food, sizeof(food), "food%d", i % 7);
        assert(ht_put(db, email, name, 6 + (i % 8), food));
    }
    DbStats s = db_stats(db);
    assert(s.entries == 200);
    assert(s.buckets >= 53);

    // spot check
    Customer *u = ht_get(db, "user199@example.com");
    assert(u && strcmp(u->name, "User199") == 0);

    db_close(db);
}

static void test_persistence_and_recommend(void) {
    HashTable *db = db_open(53);
    assert(db);

    ht_put(db, "a@x.com", "Ada Lovelace", 8, "chicken tikka masala");
    ht_put(db, "b@x.com", "Bob", 9, "tikka wraps");
    ht_put(db, "c@x.com", "Cathy", 12, "sushi");
    ht_put(db, "d@x.com", "Dan", 8, "chicken tikka");

    assert(db_save_tsv(db, "data/_test_out.tsv"));
    db_close(db);

    db = db_open(53);
    assert(db);
    assert(db_load_tsv(db, "data/_test_out.tsv"));

    Customer *out[4];
    size_t n = db_recommend(db, "a@x.com", 3, out, 4);
    assert(n >= 1);
    // likely top is d@x.com (same shoe, overlapping food tokens)
    assert(out[0] != NULL);

    db_close(db);
}

int main(void) {
    puts("Running BizDB tests...");
    test_put_get_delete();
    test_resize();
    test_persistence_and_recommend();
    puts("All tests passed.");
    return 0;
}
