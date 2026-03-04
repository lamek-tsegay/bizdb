"""
Generate a synthetic customer dataset for BizDB.

Usage:
  python tools/generate_customers.py --n 1000 --out data/customers.tsv
"""
import argparse
import random
import string

FIRST = ["Ada","Grace","Alan","Katherine","Barbara","Donald","Edsger","Tim","Linus","Margaret","Guido","Ken","Dennis"]
LAST = ["Lovelace","Hopper","Turing","Johnson","Liskov","Knuth","Dijkstra","Berners-Lee","Torvalds","Hamilton","van Rossum","Thompson","Ritchie"]
FOODS = [
    "pizza", "sushi", "tacos", "ramen", "fried chicken", "burrito", "chicken tikka masala",
    "salad", "pasta", "burgers", "pho", "shawarma", "bbq ribs", "ice cream"
]

def rand_email(first, last):
    dom = random.choice(["example.com","mail.com","school.edu","biz.io"])
    user = (first[0] + last).lower()
    user += str(random.randint(1, 9999))
    return f"{user}@{dom}"

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--n", type=int, default=200)
    ap.add_argument("--out", default="data/customers.tsv")
    args = ap.parse_args()

    random.seed(13)

    with open(args.out, "w", encoding="utf-8") as f:
        for _ in range(args.n):
            first = random.choice(FIRST)
            last = random.choice(LAST)
            name = f"{first} {last}"
            email = rand_email(first, last)
            shoe = random.randint(5, 14)
            food = random.choice(FOODS)
            f.write(f"{email}\t{name}\t{shoe}\t{food}\n")

    print(f"Wrote {args.n} rows to {args.out}")

if __name__ == "__main__":
    main()
