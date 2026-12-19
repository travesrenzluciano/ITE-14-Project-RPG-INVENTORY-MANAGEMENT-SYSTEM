/* bench.c - Performance testing and experimental comparisons.
 * Nothing here is pre-written: every number printed is measured when you run it.
 * A fixed random seed is used so each algorithm sees exactly the same data. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine.h"

#define SEED 2024

static Item master[SORT_MAX];     /* original test data */
static Item work[SORT_MAX];       /* copy that gets modified */
static volatile long sink;        /* stops the compiler from deleting search loops */

static int rand_range(int lo, int hi) { return lo + rand() % (hi - lo + 1); }

/* Fill a[] with n items. IDs are strictly increasing (so the array starts
 * sorted by ID) but not evenly spaced; other fields are random. */
static void make_items(Item a[], int n)
{
    int i;
    for (i = 0; i < n; i++) {
        a[i].itemID = 1000 + i * 37 + rand_range(0, 36);
        snprintf(a[i].itemName, NAME_LEN, "Item%d", a[i].itemID);
        a[i].category = rand_range(0, CAT_COUNT - 1);
        a[i].rarity = rand_range(0, RARITY_COUNT - 1);
        a[i].price = rand_range(1, 100000);
        a[i].weight = rand_range(1, 1000) / 10.0;
        a[i].attackPower = rand_range(0, 500);
    }
}

static void shuffle(Item a[], int n)
{
    int i;
    for (i = n - 1; i > 0; i--) {
        int j = rand_range(0, i);
        Item t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

static void check(const char *name, int ok)
{
    printf("  [%s] %s\n", ok ? "PASS" : "FAIL", name);
}

/* ===================== SEARCH ===================== */
#define SEARCHES 1000
#define REPS 50

/* mode 0 = linear, 1 = binary. Returns average comparisons and time per search. */
static void time_search(const Item a[], int n, const int keys[], int mode,
                        double *avgCmp, double *avgUs)
{
    long comparisons = 0, found = 0;
    int r, k;
    clock_t start = clock();
    for (r = 0; r < REPS; r++)
        for (k = 0; k < SEARCHES; k++) {
            int idx = (mode == 0) ? linear_search_by_id(a, n, keys[k], &comparisons)
                                  : binary_search_by_id(a, n, keys[k], &comparisons);
            if (idx >= 0) found++;
        }
    sink = found;
    *avgCmp = (double)comparisons / (REPS * SEARCHES);
    *avgUs = (double)(clock() - start) * 1e6 / CLOCKS_PER_SEC / (REPS * SEARCHES);
}

static void bench_search_edge_cases(void)
{
    Item a[20];
    long c;
    int i;
    const char *algo;

    memset(a, 0, sizeof(a));
    printf("\nSearch edge-case tests\n");
    c = 0;
    check("empty inventory: linear returns -1", linear_search_by_id(a, 0, 5, &c) == -1);
    c = 0;
    check("empty inventory: decision returns -1", smart_search_by_id(a, 0, 5, 1, &c, &algo) == -1);

    make_items(a, 1);
    a[0].itemID = 50;
    c = 0; check("one item: linear finds it", linear_search_by_id(a, 1, 50, &c) == 0);
    c = 0; check("one item: binary finds it", binary_search_by_id(a, 1, 50, &c) == 0);
    c = 0; check("one item: missing ID gives -1", binary_search_by_id(a, 1, 51, &c) == -1);

    make_items(a, 5);                       /* duplicate IDs: 5,7,7,7,9 */
    a[0].itemID = 5; a[1].itemID = 7; a[2].itemID = 7; a[3].itemID = 7; a[4].itemID = 9;
    c = 0; check("duplicates: linear returns first (index 1)", linear_search_by_id(a, 5, 7, &c) == 1);
    c = 0; check("duplicates: binary returns first (index 1)", binary_search_by_id(a, 5, 7, &c) == 1);
    c = 0; check("missing ID between values gives -1", binary_search_by_id(a, 5, 8, &c) == -1);

    make_items(a, 20);
    for (i = 0; i < 20; i++) a[i].itemID = (i + 1) * 10;
    c = 0;
    for (i = 0; i < 20; i++)
        if (binary_search_by_id(a, 20, (i + 1) * 10, &c) != i) break;
    check("binary finds all 20 sorted IDs", i == 20);
    a[3].itemID = 999;                      /* break the order on purpose */
    c = 0;
    smart_search_by_id(a, 20, 100, 0, &c, &algo);
    check("unsorted data: decision picks Linear", strstr(algo, "Linear") != NULL);
    smart_search_by_id(a, 20, 100, 1, &c, &algo);
    check("sorted data (n>=16): decision picks Binary", strstr(algo, "Binary") != NULL);
}

static void bench_search(void)
{
    int sizes[3] = {10, 100, 5000};
    int s, k;
    static int keys[SEARCHES];

    printf("\n=== SEARCH BENCHMARK (%d searches, half hits, half misses, %d repeats) ===\n",
           SEARCHES, REPS);
    printf("%-6s %-26s %12s %14s\n", "n", "Algorithm / data", "Avg compares", "Avg time (us)");
    for (s = 0; s < 3; s++) {
        int n = sizes[s];
        double cmp, us;
        const char *algo; long c = 0;

        srand(SEED);
        make_items(master, n);              /* sorted by ID */
        for (k = 0; k < SEARCHES; k++)
            keys[k] = (k % 2 == 0) ? master[rand_range(0, n - 1)].itemID : rand_range(1, 999);
        memcpy(work, master, n * sizeof(Item));
        shuffle(work, n);                   /* unsorted copy */

        time_search(work, n, keys, 0, &cmp, &us);
        printf("%-6d %-26s %12.1f %14.4f\n", n, "Linear on UNSORTED", cmp, us);
        time_search(master, n, keys, 0, &cmp, &us);
        printf("%-6d %-26s %12.1f %14.4f\n", n, "Linear on SORTED", cmp, us);
        time_search(master, n, keys, 1, &cmp, &us);
        printf("%-6d %-26s %12.1f %14.4f\n", n, "Binary on SORTED", cmp, us);
        smart_search_by_id(master, n, master[0].itemID, 1, &c, &algo);
        printf("%-6d decision framework (sorted) chooses: %s\n", n, algo);
    }
    bench_search_edge_cases();
}

/* ===================== SORT ===================== */
static void bench_sort(void)
{
    int sizes[2] = {1000, 4000};
    const char *pattern[3] = {"Random", "Already sorted", "Reverse sorted"};
    int s, p, algo;

    printf("\n=== SORT BENCHMARK (key = price, ascending) ===\n");
    for (s = 0; s < 2; s++) {
        int n = sizes[s];
        for (p = 0; p < 3; p++) {
            SortStats st;
            srand(SEED);
            make_items(master, n);
            shuffle(master, n);                              /* random order */
            if (p == 1) sort_items(master, n, ALGO_MERGE, KEY_PRICE, ORDER_ASC, &st);
            if (p == 2) sort_items(master, n, ALGO_MERGE, KEY_PRICE, ORDER_DESC, &st);

            printf("\nn = %d, input: %s\n", n, pattern[p]);
            printf("%-16s %14s %14s %12s %8s\n", "Algorithm", "Comparisons", "Swaps/Moves", "Time (ms)", "Correct");
            for (algo = ALGO_INSERTION; algo <= ALGO_QUICK; algo++) {
                memcpy(work, master, n * sizeof(Item));      /* same data for every algorithm */
                sort_items(work, n, algo, KEY_PRICE, ORDER_ASC, &st);
                printf("%-16s %14ld %14ld %12.3f %8s\n", sort_algo_name(algo),
                       st.comparisons, st.moves, st.timeMs,
                       is_sorted_by_key(work, n, KEY_PRICE, ORDER_ASC) ? "yes" : "NO");
            }
        }
    }
    /* Other keys and descending order still work: quick functional check. */
    printf("\nFunctional check on other keys (n = 200):\n");
    srand(SEED);
    make_items(master, 200);
    shuffle(master, 200);
    for (algo = ALGO_INSERTION; algo <= ALGO_QUICK; algo++) {
        SortStats st;
        int ok;
        memcpy(work, master, 200 * sizeof(Item));
        sort_items(work, 200, algo, KEY_WEIGHT, ORDER_DESC, &st);
        ok = is_sorted_by_key(work, 200, KEY_WEIGHT, ORDER_DESC);
        memcpy(work, master, 200 * sizeof(Item));
        sort_items(work, 200, algo, KEY_ATTACK, ORDER_ASC, &st);
        ok = ok && is_sorted_by_key(work, 200, KEY_ATTACK, ORDER_ASC);
        memcpy(work, master, 200 * sizeof(Item));
        sort_items(work, 200, algo, KEY_ID, ORDER_ASC, &st);
        ok = ok && is_sorted_by_key(work, 200, KEY_ID, ORDER_ASC);
        check(sort_algo_name(algo), ok);
    }
}

/* ===================== HASH ===================== */
void bench_hash_collision_demo(void)
{
    Item it;
    int ids[6] = {11, 22, 33, 44, 5, 16};   /* 11,22,33,44 all hash to bucket 0 when size = 11 */
    int i;
    HashStats s;

    printf("\n=== HASH COLLISION DEMO (11 buckets, hash = id %% 11) ===\n");
    hash_init(11);
    make_items(&it, 1);
    for (i = 0; i < 6; i++) {
        it.itemID = ids[i];
        hash_insert(&it);
    }
    hash_get_stats(&s);
    printf("Inserted 6 IDs. Collisions counted: %ld\n", s.collisions);
    hash_print_table(11);
    check("duplicate ID is rejected", hash_insert(&it) == 0);
    hash_reset_stats();
    check("search finds ID 22 inside a chain", hash_search(22, NULL) == 1);
    hash_get_stats(&s);
    printf("  nodes visited to find 22: %ld\n", s.nodesVisited);
    check("delete middle node (33)", hash_delete(33) == 1);
    check("delete head node (44)", hash_delete(44) == 1);
    check("deleted ID is no longer found", hash_search(33, NULL) == 0);
    check("remaining chain member still found (11)", hash_search(11, NULL) == 1);
    printf("After deletes:\n");
    hash_print_table(11);
}

void bench_hash_load_factors(void)
{
    double loads[4] = {0.25, 0.50, 0.75, 0.90};
    int N = 1000, L, i;

    printf("\n=== HASH LOAD FACTOR EXPERIMENT (%d random IDs, separate chaining) ===\n", N);
    printf("%-6s %8s %11s %8s %9s %12s %12s\n",
           "Load", "Buckets", "Collisions", "Used", "LongChain", "Nodes/hit", "Nodes/miss");
    for (L = 0; L < 4; L++) {
        HashStats s;
        long collisions;
        int buckets = (int)(N / loads[L] + 0.5), used, longest;
        double perHit, perMiss;

        srand(SEED);
        make_items(master, N);
        hash_init(buckets);
        for (i = 0; i < N; i++) hash_insert(&master[i]);
        hash_get_stats(&s);
        collisions = s.collisions;
        used = hash_used_buckets();
        longest = hash_longest_chain();

        hash_reset_stats();                          /* successful searches */
        for (i = 0; i < N; i++) hash_search(master[i].itemID, NULL);
        hash_get_stats(&s);
        perHit = (double)s.nodesVisited / s.searches;

        hash_reset_stats();                          /* unsuccessful searches (IDs < 1000 never exist) */
        for (i = 0; i < N; i++) hash_search(rand_range(1, 999), NULL);
        hash_get_stats(&s);
        perMiss = (double)s.nodesVisited / s.searches;

        printf("%-6.2f %8d %11ld %8d %9d %12.2f %12.2f\n",
               loads[L], buckets, collisions, used, longest, perHit, perMiss);
    }
    /* delete test on the last table */
    for (i = 0; i < 100; i++) hash_delete(master[i].itemID);
    check("after deleting 100 items, count = 900", hash_count() == N - 100);
    check("a deleted ID cannot be found", hash_search(master[0].itemID, NULL) == 0);
    check("a kept ID can still be found", hash_search(master[500].itemID, NULL) == 1);
}

/* ===================== KNAPSACK ===================== */
static void bench_knapsack(void)
{
    Item demo[4];
    int dn, sizes[4] = {8, 12, 16, 20}, s, t, i, TRIALS = 30;
    double cap;

    printf("\n=== KNAPSACK: Greedy vs Divide-and-Conquer ===\n");
    printf("Dataset 1 - hand-made case where Greedy fails:");
    load_knapsack_demo(demo, &dn, &cap);
    knapsack_compare(demo, dn, cap);

    printf("\nRandom datasets (capacity 20 kg, %d trials per size)\n", TRIALS);
    printf("%-4s %-14s %-16s %-14s %-14s %-14s\n", "n", "Greedy optimal", "Greedy/Optimal", "Greedy us", "D&C us", "D&C calls");
    for (s = 0; s < 4; s++) {
        int n = sizes[s], optimalCount = 0;
        double pctSum = 0, gUs = 0, dUs = 0, calls = 0;
        srand(SEED + n);
        for (t = 0; t < TRIALS; t++) {
            Item items[MAX_ITEMS];
            KnapResult g, d;
            for (i = 0; i < n; i++) {
                items[i].itemID = i + 1;
                snprintf(items[i].itemName, NAME_LEN, "Item%d", i + 1);
                items[i].category = CAT_MATERIAL; items[i].rarity = RARITY_COMMON;
                items[i].price = rand_range(10, 500);
                items[i].weight = rand_range(10, 100) / 10.0;
                items[i].attackPower = 0;
            }
            greedy_knapsack(items, n, 20.0, &g);
            dc_knapsack(items, n, 20.0, &d);
            if (g.totalValue == d.totalValue) optimalCount++;
            pctSum += d.totalValue > 0 ? 100.0 * g.totalValue / d.totalValue : 100.0;
            gUs += g.timeUs; dUs += d.timeUs; calls += d.steps;
        }
        printf("%-4d %5d / %-8d %14.1f%% %14.3f %14.3f %14.0f\n", n, optimalCount, TRIALS,
               pctSum / TRIALS, gUs / TRIALS, dUs / TRIALS, calls / TRIALS);
    }
}

/* ===================== MENU ===================== */
void bench_menu(void)
{
    int choice;
    do {
        printf("\n--- ALGORITHM PERFORMANCE TESTING ---\n");
        printf("1. Searching\n2. Sorting\n3. Hash load factors\n4. Hash collision demo\n");
        printf("5. Greedy vs Divide-and-Conquer\n6. Run everything\n0. Back\n");
        choice = read_int("Choose: ");
        if (choice == 1 || choice == 6) bench_search();
        if (choice == 2 || choice == 6) bench_sort();
        if (choice == 3 || choice == 6) bench_hash_load_factors();
        if (choice == 4 || choice == 6) bench_hash_collision_demo();
        if (choice == 5 || choice == 6) bench_knapsack();
    } while (choice != 0);
}
