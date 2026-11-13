import csv
from collections import defaultdict
import matplotlib.pyplot as plt

rows = list(csv.DictReader(open("results.csv")))
methods = ["Brute force", "Held-Karp", "Nearest neighbour", "2-opt", "Hybrid"]

def series(method, column):
    xs, ys = [], []
    for r in rows:
        if r["method"] == method and r[column] != "":
            xs.append(int(r["stops"]))
            ys.append(float(r[column]))
    return xs, ys

plt.figure(figsize=(7, 4.5))
for m in methods:
    xs, ys = series(m, "avg_ms")
    plt.plot(xs, ys, marker="o", label=m)
plt.yscale("log")
plt.xlabel("Number of stops (start included)")
plt.ylabel("Average time (ms, log scale)")
plt.title("Running time of the ordering methods")
plt.legend()
plt.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig("time.png", dpi=150)

plt.figure(figsize=(7, 4.5))
for m in methods:
    xs, ys = series(m, "avg_steps")
    plt.plot(xs, ys, marker="o", label=m)
plt.yscale("log")
plt.xlabel("Number of stops (start included)")
plt.ylabel("Average work (orders or steps, log scale)")
plt.title("Work done by the ordering methods")
plt.legend()
plt.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig("work.png", dpi=150)

plt.figure(figsize=(7, 4.5))
for m in ["Nearest neighbour", "2-opt", "Hybrid"]:
    xs, ys = series(m, "avg_gap_percent")
    plt.plot(xs, ys, marker="o", label=m)
plt.xlabel("Number of stops (start included)")
plt.ylabel("Average gap from exact (%)")
plt.title("How far the fast methods are from the exact answer")
plt.legend()
plt.grid(True, alpha=0.3)
plt.tight_layout()
plt.savefig("gap.png", dpi=150)

sel = list(csv.DictReader(open("select.csv")))
if sel:
    plt.figure(figsize=(7, 4.5))
    plt.plot([int(r["stops"]) for r in sel], [float(r["avg_value_percent_of_exact"]) for r in sel], marker="o")
    plt.ylim(0, 105)
    plt.xlabel("Number of stops (start included)")
    plt.ylabel("Value of chosen plan (% of exact best)")
    plt.title("Place choice compared with the exact answer")
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig("select.png", dpi=150)
print("Saved time.png, work.png, gap.png and select.png")
