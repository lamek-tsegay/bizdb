#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "customer_db.h"

#define LINE_MAX_LEN 1024
#define TOK_MAX 32

static void print_help(void) {
    puts(
        "BizDB — a tiny customer database with a dynamic hash table.\n"
        "\n"
        "Commands:\n"
        "  help\n"
        "  add <email> <shoe_size> <name> <favorite_food>\n"
        "      - name/food can be quoted: add a@b.com 9 \"Ada Lovelace\" \"chicken tikka\"\n"
        "  get <email>\n"
        "  del <email>\n"
        "  list [limit]\n"
        "  search name <substring>\n"
        "  search food <substring>\n"
        "  recommend <email> [k]\n"
        "  stats\n"
        "  save [path]\n"
        "  load [path]\n"
        "  quit\n"
    );
}

static void rstrip(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) {
        s[n-1] = '\0';
        n--;
    }
}

static size_t tokenize(char *line, char *out[TOK_MAX]) {
    size_t n = 0;
    char *p = line;

    while (*p && n < TOK_MAX) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;

        if (*p == '"') {
            p++;
            out[n++] = p;
            while (*p && *p != '"') p++;
            if (*p == '"') { *p = '\0'; p++; }
        } else {
            out[n++] = p;
            while (*p && *p != ' ' && *p != '\t') p++;
            if (*p) { *p = '\0'; p++; }
        }
    }
    return n;
}

static void print_customer(const Customer *c) {
    printf("email: %s\nname: %s\nshoe_size: %d\nfavorite_food: %s\n",
           c->email, c->name, c->shoe_size, c->favorite_food);
}

typedef struct ListCtx { size_t printed; size_t limit; } ListCtx;
static void list_visit(const Customer *c, void *ctxp) {
    ListCtx *ctx = (ListCtx*)ctxp;
    if (ctx->limit && ctx->printed >= ctx->limit) return;
    printf("%s\t%s\t%d\t%s\n", c->email, c->name, c->shoe_size, c->favorite_food);
    ctx->printed++;
}

static bool contains_substr_ci(const char *hay, const char *needle) {
    if (!hay || !needle) return false;
    if (needle[0] == '\0') return true;

    // simple case-insensitive search
    for (size_t i = 0; hay[i]; i++) {
        size_t j = 0;
        while (hay[i+j] && needle[j]) {
            char a = hay[i+j];
            char b = needle[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
            j++;
        }
        if (needle[j] == '\0') return true;
    }
    return false;
}

typedef struct SearchCtx { const char *field; const char *q; size_t shown; } SearchCtx;

static bool pred_name(const Customer *c, void *ctxp) {
    SearchCtx *ctx = (SearchCtx*)ctxp;
    return contains_substr_ci(c->name, ctx->q);
}
static bool pred_food(const Customer *c, void *ctxp) {
    SearchCtx *ctx = (SearchCtx*)ctxp;
    return contains_substr_ci(c->favorite_food, ctx->q);
}

int main(int argc, char **argv) {
    const char *db_path = "data/customers.tsv";
    if (argc >= 3 && strcmp(argv[1], "--db") == 0) db_path = argv[2];

    HashTable *db = db_open(97);
    if (!db) {
        fprintf(stderr, "error: failed to allocate db\n");
        return 1;
    }
    db_load_tsv(db, db_path);

    puts("BizDB ready. Type 'help' for commands.");
    char line[LINE_MAX_LEN];

    while (1) {
        printf("bizdb> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        rstrip(line);
        if (line[0] == '\0') continue;

        char *toks[TOK_MAX];
        size_t nt = tokenize(line, toks);
        if (nt == 0) continue;

        if (strcmp(toks[0], "help") == 0) {
            print_help();
        } else if (strcmp(toks[0], "quit") == 0 || strcmp(toks[0], "exit") == 0) {
            db_save_tsv(db, db_path);
            break;
        } else if (strcmp(toks[0], "add") == 0) {
            if (nt < 5) {
                puts("usage: add <email> <shoe_size> <name> <favorite_food>");
                continue;
            }
            const char *email = toks[1];
            int shoe = atoi(toks[2]);
            const char *name = toks[3];
            const char *food = toks[4];

            if (ht_put(db, email, name, shoe, food)) puts("ok");
            else puts("error: add failed");
        } else if (strcmp(toks[0], "get") == 0) {
            if (nt < 2) { puts("usage: get <email>"); continue; }
            Customer *c = ht_get(db, toks[1]);
            if (!c) puts("not found");
            else print_customer(c);
        } else if (strcmp(toks[0], "del") == 0) {
            if (nt < 2) { puts("usage: del <email>"); continue; }
            puts(ht_delete(db, toks[1]) ? "deleted" : "not found");
        } else if (strcmp(toks[0], "list") == 0) {
            ListCtx ctx = {0, 0};
            if (nt >= 2) ctx.limit = (size_t)strtoul(toks[1], NULL, 10);
            ht_foreach(db, list_visit, &ctx);
        } else if (strcmp(toks[0], "search") == 0) {
            if (nt < 3) { puts("usage: search name|food <substring>"); continue; }
            Customer *hits[256];
            SearchCtx sctx = { toks[1], toks[2], 0 };
            size_t total = 0;

            if (strcmp(toks[1], "name") == 0) total = db_filter(db, pred_name, &sctx, hits, 256);
            else if (strcmp(toks[1], "food") == 0) total = db_filter(db, pred_food, &sctx, hits, 256);
            else { puts("usage: search name|food <substring>"); continue; }

            size_t shown = total < 256 ? total : 256;
            for (size_t i = 0; i < shown; i++) {
                printf("%s\t%s\t%d\t%s\n", hits[i]->email, hits[i]->name, hits[i]->shoe_size, hits[i]->favorite_food);
            }
            if (total > shown) printf("... (%zu more)\n", total - shown);
        } else if (strcmp(toks[0], "recommend") == 0) {
            if (nt < 2) { puts("usage: recommend <email> [k]"); continue; }
            size_t k = 5;
            if (nt >= 3) k = (size_t)strtoul(toks[2], NULL, 10);
            Customer *out[32];
            size_t n = db_recommend(db, toks[1], k, out, 32);
            if (n == 0) { puts("no recommendations (email not found or db too small)"); continue; }
            for (size_t i = 0; i < n; i++) {
                printf("%zu) %s\t%s\t%d\t%s\n", i+1, out[i]->email, out[i]->name, out[i]->shoe_size, out[i]->favorite_food);
            }
        } else if (strcmp(toks[0], "stats") == 0) {
            DbStats s = db_stats(db);
            printf("entries: %zu\nbuckets: %zu\nload_factor: %.3f\nlongest_chain: %zu\n",
                   s.entries, s.buckets, s.load_factor, s.longest_chain);
        } else if (strcmp(toks[0], "save") == 0) {
            const char *path = (nt >= 2) ? toks[1] : db_path;
            puts(db_save_tsv(db, path) ? "saved" : "error: save failed");
        } else if (strcmp(toks[0], "load") == 0) {
            const char *path = (nt >= 2) ? toks[1] : db_path;
            puts(db_load_tsv(db, path) ? "loaded" : "error: load failed");
        } else {
            puts("unknown command (type 'help')");
        }
    }

    db_close(db);
    return 0;
}
