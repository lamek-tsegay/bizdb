#include "customer_db.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

HashTable *db_open(size_t initial_capacity) {
    return ht_create(initial_capacity);
}

void db_close(HashTable *db) {
    ht_free(db);
}

static void rstrip_newline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) {
        s[n-1] = '\0';
        n--;
    }
}

bool db_load_tsv(HashTable *db, const char *path) {
    if (!db || !path) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        rstrip_newline(line);
        if (line[0] == '\0') continue;

        char *email = strtok(line, "\t");
        char *name = strtok(NULL, "\t");
        char *shoe = strtok(NULL, "\t");
        char *food = strtok(NULL, "\t");

        if (!email || !name || !shoe || !food) continue;

        int shoe_size = atoi(shoe);
        ht_put(db, email, name, shoe_size, food);
    }
    fclose(f);
    return true;
}

static void save_one(const Customer *c, void *ctx) {
    FILE *f = (FILE*)ctx;
    fprintf(f, "%s\t%s\t%d\t%s\n", c->email, c->name, c->shoe_size, c->favorite_food);
}

bool db_save_tsv(const HashTable *db, const char *path) {
    if (!db || !path) return false;
    FILE *f = fopen(path, "w");
    if (!f) return false;
    ht_foreach(db, save_one, f);
    fclose(f);
    return true;
}

DbStats db_stats(const HashTable *db) {
    DbStats s;
    s.entries = db ? db->size : 0;
    s.buckets = db ? db->capacity : 0;
    s.load_factor = ht_load_factor(db);
    s.longest_chain = ht_longest_chain(db);
    return s;
}

typedef struct FilterCtx {
    db_predicate_fn pred;
    void *pred_ctx;
    Customer **out;
    size_t out_cap;
    size_t n;
} FilterCtx;

static void filter_visit(const Customer *c, void *ctxp) {
    FilterCtx *ctx = (FilterCtx*)ctxp;
    if (!ctx->pred(c, ctx->pred_ctx)) return;
    if (ctx->n < ctx->out_cap) {
        ctx->out[ctx->n] = (Customer*)c; // non-owning pointer
    }
    ctx->n++;
}

size_t db_filter(const HashTable *db, db_predicate_fn pred, void *ctx,
                 Customer **out, size_t out_cap) {
    if (!db || !pred) return 0;
    FilterCtx fctx = { pred, ctx, out, out_cap, 0 };
    ht_foreach(db, filter_visit, &fctx);
    return fctx.n;
}

/* --------- Recommendation (simple similarity) ---------
   score = 5 - abs(shoe_diff) + 2*(food token overlap)
   (This is intentionally lightweight, fast, and explainable.)
*/

static void lower_ascii(char *s) {
    for (; s && *s; s++) *s = (char)tolower((unsigned char)*s);
}

static size_t tokenize_food(const char *food, char tokens[][32], size_t max_toks) {
    if (!food) return 0;
    char buf[256];
    strncpy(buf, food, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';
    lower_ascii(buf);

    size_t n = 0;
    char *p = buf;
    while (*p && n < max_toks) {
        while (*p && !isalnum((unsigned char)*p)) p++;
        if (!*p) break;
        char *start = p;
        while (*p && isalnum((unsigned char)*p)) p++;
        size_t len = (size_t)(p - start);
        if (len == 0) continue;
        if (len > 31) len = 31;
        memcpy(tokens[n], start, len);
        tokens[n][len] = '\0';
        n++;
    }
    return n;
}

static int food_overlap(const char *a, const char *b) {
    char ta[16][32], tb[16][32];
    size_t na = tokenize_food(a, ta, 16);
    size_t nb = tokenize_food(b, tb, 16);
    int overlap = 0;
    for (size_t i = 0; i < na; i++) {
        for (size_t j = 0; j < nb; j++) {
            if (strcmp(ta[i], tb[j]) == 0) {
                overlap++;
                break;
            }
        }
    }
    return overlap;
}

typedef struct Scored {
    Customer *c;
    double score;
} Scored;

typedef struct RecCtx {
    const Customer *query;
    Scored *arr;
    size_t cap;
    size_t n;
} RecCtx;

static void rec_visit(const Customer *c, void *ctxp) {
    RecCtx *ctx = (RecCtx*)ctxp;
    if (c == ctx->query) return;

    int shoe_diff = c->shoe_size - ctx->query->shoe_size;
    if (shoe_diff < 0) shoe_diff = -shoe_diff;

    int overlap = food_overlap(c->favorite_food, ctx->query->favorite_food);
    double score = 5.0 - (double)shoe_diff + 2.0 * (double)overlap;

    if (ctx->n < ctx->cap) {
        ctx->arr[ctx->n].c = (Customer*)c;
        ctx->arr[ctx->n].score = score;
    }
    ctx->n++;
}

static int cmp_scored_desc(const void *a, const void *b) {
    const Scored *x = (const Scored*)a;
    const Scored *y = (const Scored*)b;
    if (x->score < y->score) return 1;
    if (x->score > y->score) return -1;
    return 0;
}

size_t db_recommend(const HashTable *db, const char *email, size_t k,
                    Customer **out, size_t out_cap) {
    if (!db || !email || !out || out_cap == 0) return 0;
    Customer *q = ht_get((HashTable*)db, email);
    if (!q) return 0;

    // score everyone (up to entries)
    size_t nmax = db->size > 0 ? db->size - 1 : 0;
    if (nmax == 0) return 0;

    Scored *tmp = (Scored*)calloc(nmax, sizeof(Scored));
    if (!tmp) return 0;

    RecCtx ctx = { q, tmp, nmax, 0 };
    ht_foreach(db, rec_visit, &ctx);

    size_t n = ctx.n;
    if (n > nmax) n = nmax;

    qsort(tmp, n, sizeof(Scored), cmp_scored_desc);

    size_t want = k;
    if (want > n) want = n;
    if (want > out_cap) want = out_cap;

    for (size_t i = 0; i < want; i++) {
        out[i] = tmp[i].c;
    }

    free(tmp);
    return want;
}
