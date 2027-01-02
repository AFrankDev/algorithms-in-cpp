# Algorithms in C++

Algorithms and data structures implemented from scratch in C++17. No libraries, no framework — written to understand how each one actually works.

Any C++17 compiler works (g++, clang++, or MSVC). Every program runs its own tests in `main()` with assertions and prints a pass line when everything holds.

MIT licensed.

## What's inside

- [binary_search.cpp](binary-search/binary_search.cpp) — finds a target in a sorted list by halving the range on every step, plus lower/upper bound helpers
- [selection_sort.cpp](selection-sort/selection_sort.cpp) — repeatedly picks the smallest remaining value and swaps it into place
- [recursion.cpp](recursion/recursion.cpp) — factorial and fibonacci done recursively, with a memo table so each value is computed once
- [quicksort.cpp](quicksort/quicksort.cpp) — sorts in place by partitioning around a median-of-three pivot
- [hash_table.cpp](hash-table/hash_table.cpp) — key/value store with separate chaining, FNV-1a hashing, and automatic rehash
- [bfs.cpp](breadth-first-search/bfs.cpp) — walks a graph level by layer to find the shortest path between two nodes
- [binary_search_tree.cpp](binary-search-tree/binary_search_tree.cpp) — insert, search, and delete following one branch at a time
- [depth_first_search.cpp](depth-first-search/depth_first_search.cpp) — dives deep down one branch first: graph DFS, tree traversals, cycle detection
- [huffman_coding.cpp](huffman-coding/huffman_coding.cpp) — builds an optimal prefix code from character frequencies, encodes and decodes text
- [avl_tree.cpp](avl-tree/avl_tree.cpp) — self-balancing search tree that rotates nodes back into shape after every change
- [splay_tree.cpp](splay-tree/splay_tree.cpp) — moves the node you just touched up to the root, so hot keys rise to the top
- [b_tree.cpp](b-tree/b_tree.cpp) — each node holds several sorted keys and splits when full, the way databases store data on disk

- [dijkstra.cpp](dijkstra/dijkstra.cpp) — finds the cheapest path from one node to every other when edges have different costs

- [greedy_scheduling.cpp](greedy-scheduling/greedy_scheduling.cpp) — picks the largest set of activities that never overlap, finishing soonest first

- [greedy_knapsack.cpp](greedy-knapsack/greedy_knapsack.cpp) — fills a knapsack with the best value per unit weight first, splitting the last item if needed

- [set_cover.cpp](set-cover/set_cover.cpp) — greedily picks the set covering the most uncovered elements each round

- [dp_knapsack.cpp](dp-knapsack/dp_knapsack.cpp) — 0/1 knapsack with dynamic programming, one rolling row, replays the choices backwards

- [longest_common_substring.cpp](longest-common-substring/longest_common_substring.cpp) — finds the longest run of characters appearing in both strings, dp with two rolling rows

- [levenshtein_edit_distance.cpp](levenshtein-edit-distance/levenshtein_edit_distance.cpp) — edit distance between two strings, two-row dp, plus the edit script itself

- [k_nearest_neighbors.cpp](k-nearest-neighbors/k_nearest_neighbors.cpp) — classifies a point by the majority vote of its k closest training points

- [linear_regression.cpp](linear-regression/linear_regression.cpp) — fits a line to points with least squares, gives slope, intercept, and R2

- [inverted_index.cpp](inverted-index/inverted_index.cpp) — maps each term to the documents containing it, posting lists stay sorted for AND/OR queries

- [longest_common_subsequence.cpp](longest-common-subsequence/longest_common_subsequence.cpp) — finds the longest string contained in both inputs as scattered characters, dp over prefixes then backtracks
- [fourier_transform.cpp](fourier-transform/fourier_transform.cpp) — naive DFT and radix-2 FFT side by side, forward/inverse round-trip verified against the naive transform
- [map_reduce.cpp](map-reduce/map_reduce.cpp) — word-count pipeline: map, shuffle, reduce, the shape of a distributed job in one process
- [bloom_filter.cpp](bloom_filter/bloom_filter.cpp) — probabilistic set that answers "definitely not here" or "maybe here", double hashing, false-positive rate checked against theory
- [hyperloglog.cpp](hyperloglog/hyperloglog.cpp) — estimates how many distinct items a stream holds using tiny sketches, error bounds asserted
- [diffie_hellman.cpp](diffie-hellman/diffie_hellman.cpp) — two sides turn public numbers into the same shared secret, square-and-multiply modular exponentiation
- [locality_sensitive_hashing.cpp](locality-sensitive-hashing/locality_sensitive_hashing.cpp) — finds similar items without comparing every pair, minhash signatures plus banded buckets

## Run

```bash
g++ -std=c++17 -O2 -o run binary-search/binary_search.cpp && ./run
```

Any other file works the same way. To run all of them:

```bash
for f in */*.cpp; do
  g++ -std=c++17 -O2 -o /tmp/alg "$f" && /tmp/alg > /dev/null \
    && echo "PASS $f" || echo "FAIL $f"
done
```
