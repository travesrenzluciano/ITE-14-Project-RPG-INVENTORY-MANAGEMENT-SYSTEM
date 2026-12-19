RPG INVENTORY MANAGEMENT SYSTEM
===============================

1. WHAT IT IS
-------------
A console, menu-driven inventory manager for an RPG player. It is built to
demonstrate searching, sorting, hashing, greedy vs divide-and-conquer, and
complexity analysis. Every algorithm is written by hand (no qsort, bsearch, etc.).

2. FILES
--------
engine.h        Item struct, constants, shared declarations (has header guards)
main.c          Menu, fixed-size inventory array, input/display helpers, sync with hash
search.c        Linear Search, Binary Search, runtime decision function
sort.c          Insertion, Merge, Heap, Quick Sort + comparison/move/time counters
hash.c          Hash table, separate chaining, collision + search counters
optimization.c  Greedy and recursive 0/1 knapsack (divide and conquer)
bench.c         Experiments: search, sort, hash load factors, knapsack, edge cases
REFLECTION_MEMBER_1.md  Team member 1 reflection: searching and sorting
REFLECTION_MEMBER_2.md  Team member 2 reflection: hashing and integration
REFLECTION_MEMBER_3.md  Team member 3 reflection: optimization and testing

3. COMPILING AND RUNNING (GCC)
------------------------------
    gcc -std=c99 -Wall -Wextra -o rpg main.c search.c sort.c hash.c optimization.c bench.c
    ./rpg                    (Windows: rpg.exe)

Quick start: Option 1 -> 2 (load 10 sample items), then try options 2-7.
Option 8 -> 6 runs every experiment and prints the result tables.
(The code compiles with no warnings under -Wall -Wextra -pedantic and runs
clean under -fsanitize=address,undefined.)

4. HOW THE MODULES CONNECT
--------------------------
main.c owns the array. When an item is added or deleted, main.c updates BOTH the
array and the hash table, so they never disagree. search.c / sort.c / optimization.c
receive the array as a parameter and never touch main.c's data. hash.c keeps its
table private (static). bench.c only calls the public functions of the other modules.

5. MODULE NOTES
---------------
SEARCH
  linear_search_by_id    scans left to right; returns first match or -1.
  binary_search_by_id    needs ascending IDs; on a match it keeps looking left,
                         so duplicate IDs return the FIRST one (same as linear).
  smart_search_by_id     decision framework:
                           unsorted                -> Linear
                           sorted but n < 16       -> Linear (gain is negligible)
                           sorted and n >= 16      -> Binary
                         main.c keeps a "sortedById" flag (set after an ascending
                         ID sort, cleared when an out-of-order ID is added or another
                         sort is done), so the decision itself costs O(1).
  Evidence: run Option 8 -> 1. At n=100 linear needs ~75 comparisons on average,
  binary ~6; at n=10 the difference in real time is tiny, which is why a threshold exists.

SORT
  One compare() function (by ID / price / weight / attack, asc / desc) is shared by
  all four sorts, so counts are fair. Moves = element copies (insertion, merge) or
  swaps (heap, quick). Time uses clock() from time.h.
  Quick Sort uses the last element as pivot on purpose: it is easy to explain, and
  it visibly hits its O(n^2) worst case on sorted and reverse-sorted input.

HASH
  hash = itemID % bucketCount. Each bucket is a linked list. Insert adds at the head
  (and counts a collision if the bucket was not empty). Search walks the chain and
  counts nodes visited. Delete unlinks head or middle nodes and frees them.
  The real inventory uses 211 buckets. Option 8 -> 3 tests load factors 0.25, 0.50,
  0.75, 0.90 with 1000 items. Option 8 -> 4 shows a hand-made collision chain.

OPTIMIZATION (carrying capacity)
  Greedy: sort by price/weight (descending), take whatever still fits. Fast, not always optimal.
  Divide and Conquer: recursion; for each item choose "reject" or "select",
  solve both smaller problems, keep the better. Always optimal, but 2^n work, so it
  is limited to 22 items. Whole items only (a sword can't be half taken), so
  fractional knapsack is not used.
  Option 7 -> 2 is a ready-made case: capacity 20 kg, Greedy = 170, Optimal = 220.

6. COMPLEXITY ANALYSIS  (n = number of items, alpha = n / buckets)
------------------------------------------------------------------
Algorithm            Best (Omega)   Average (Theta)  Worst (O)    Space
-------------------  -------------  ---------------  -----------  ------
Linear search        1              n                n            1
Binary search *      log n          log n            log n        1
Insertion sort       n              n^2              n^2          1
Merge sort           n log n        n log n          n log n      n
Heap sort            n log n **     n log n          n log n      1
Quick sort           n log n        n log n          n^2          log n to n
Hash insert/search   1              1 + alpha        n            n
Hash delete          1              1 + alpha        n            -
Greedy knapsack      n^2 ***        n^2              n^2          n
D&C 0/1 knapsack     n ****         2^n              2^n          n (stack)

 *   Our binary search continues left after a hit (to return the first duplicate), so
     it always takes about log n steps. A version that stops at the first hit has best case Omega(1).
 **  Heap sort best case is Omega(n) only if all keys are equal; for general data it is n log n.
 *** Because we sort ratios with insertion sort (best case n when already ordered by ratio).
     Replacing it with merge sort makes Greedy Theta(n log n).
 **** Only when capacity runs out immediately (every call returns quickly).

Where Theta applies (best = worst), the bound is tight, e.g. merge sort Theta(n log n).
Big-O is an upper bound, Omega a lower bound, Theta both at once.

Recurrences and how they come from the code:
  Binary search      T(n) = T(n/2) + c          one comparison, then one half       -> Theta(log n)
  Merge sort         T(n) = 2T(n/2) + cn        two halves + linear merge           -> Theta(n log n)
                     (Master Theorem: a=2, b=2, f(n)=n = n^(log2 2), case 2)
  Quick sort best    T(n) = 2T(n/2) + cn        pivot splits evenly                 -> Theta(n log n)
  Quick sort worst   T(n) = T(n-1) + cn         pivot is min or max (sorted input)  -> Theta(n^2)
  D&C knapsack       T(n) = 2T(n-1) + c         skip branch + take branch           -> Theta(2^n)
  Heap sort          build heap O(n) + (n-1) sift-downs each O(log n)               -> O(n log n)

Theory vs experiment (from a real run; your numbers will differ slightly by machine):
  - Insertion sort on n = 4000 reverse sorted did 7,997,999 comparisons ~ n^2/2
    (n(n-1)/2 = 7,998,000). On already-sorted data it did only 3,999 ~ n-1.
  - Quick sort on already-sorted n = 4000 did 7,998,000 comparisons = n(n-1)/2:
    the worst-case recurrence T(n)=T(n-1)+cn, confirmed. On random data it needed ~55,768,
    close to n log2 n = 47,900 (times a small constant).
  - Merge sort comparisons stay between 24,176 and 42,846 for n = 4000, near n log2 n,
    whatever the input order.
  - Greedy vs D&C: D&C calls grow about 4-5x each time n grows by 4 items
    (277, 1516, 6932, 25311 for n = 8, 12, 16, 20), exponential growth (pruned by the 20 kg limit).
    Greedy time grows only slightly.

7. SAMPLE TEST CASES COVERED (all in Option 8)
----------------------------------------------
 Empty inventory, one item, duplicate IDs (5,7,7,7,9), missing IDs, 20-item sorted array.
 Sorting on random, already-sorted and reverse-sorted data, n = 1000 and 4000, same data for every algorithm,
 each result verified as sorted. Extra check of weight/attack/ID keys and descending order.
 Hash: collision chain (IDs 11,22,33,44 in 11 buckets), duplicate insert, delete head/middle,
 load factors 0.25-0.90, delete 100 of 1000 items.
 Knapsack: hand-made failing case for Greedy + 30 random trials each for n = 8, 12, 16, 20.

8. KNOWN LIMITS
---------------
 - Inventory holds at most 100 items; sort and benchmark buffers hold 5000.
 - Recursive knapsack is limited to 22 items (exponential time).
 - Names are cut to 31 characters. Item IDs must be positive.
