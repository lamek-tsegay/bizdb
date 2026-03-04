# BizDB (Customer Database)

A tiny **command-line database** written in C that stores customer profiles in a **dynamically resizing hash table** (separate chaining).  
It started as a CSE13S HW7 hash-table assignment and was upgraded into a portfolio-grade project with:

- ✅ Dynamic resizing + load-factor tracking
- ✅ TSV persistence (`load` / `save`)
- ✅ Safer REPL input (supports quoted fields)
- ✅ Search (`search name|food <substring>`)
- ✅ “ML-ish” recommendations (`recommend <email> [k]`) using an **explainable similarity score**
- ✅ Unit tests + sanitizers + Valgrind target

## Build

```bash
make
```

Run:

```bash
make run
# or
bin/bizdb --db data/customers.tsv
```

Run tests:

```bash
make test
make sanitize   # AddressSanitizer + UBSan
make valgrind   # leak check
```

## Using the REPL

Type `help` to see commands.

Examples:

```text
bizdb> add ada@x.com 8 "Ada Lovelace" "chicken tikka masala"
ok
bizdb> get ada@x.com
email: ada@x.com
name: Ada Lovelace
shoe_size: 8
favorite_food: chicken tikka masala

bizdb> search food tikka
ada@x.com    Ada Lovelace    8    chicken tikka masala
...

bizdb> recommend ada@x.com 3
1) d@x.com    Dan    8    chicken tikka
2) b@x.com    Bob    9    tikka wraps
...
```

## Recommendation model (simple + explainable)

For a query customer **Q** and candidate customer **C**:

```
score = 5 - abs(shoe_size(Q) - shoe_size(C)) + 2 * food_token_overlap(Q, C)
```

This isn’t “heavy ML” (on purpose): it’s fast, transparent, and shows how to build a practical feature on top of a core data structure.

## Project layout

```
include/        public headers
src/            implementation + CLI
tests/          unit tests
data/           sample TSV dataset
tools/          helper scripts
```

## Resume bullets (copy/paste)

- Built a CLI customer database in C using a dynamically resizing hash table (separate chaining), achieving expected O(1) inserts/gets and tracking load factor + collision chains.
- Implemented robust persistence (TSV import/export), interactive REPL commands, and substring search across fields for fast lookup and data exploration.
- Added an explainable recommendation feature (k-NN style scoring) and shipped unit tests with AddressSanitizer/UBSan and Valgrind leak checking.
