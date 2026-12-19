/* optimization.c - Greedy vs Divide-and-Conquer for the carrying-capacity problem.
 * Whole items only (0/1 knapsack): a sword cannot be "half taken". */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "engine.h"

#define EPS 1e-9   /* tolerance for comparing weights stored as doubles */

/* ====================== GREEDY ====================== */
static double ratio(const Item items[], int i)
{
    return items[i].price / items[i].weight;     /* value per kg */
}

/* One greedy run: sort item indexes by ratio (high first), then take every
 * item that still fits. */
static void greedy_core(const Item items[], int n, double cap, KnapResult *r)
{
    int order[MAX_ITEMS];
    int i, j;

    memset(r->taken, 0, sizeof(r->taken));
    r->totalValue = 0; r->totalWeight = 0.0; r->itemCount = 0; r->steps = n;

    for (i = 0; i < n; i++) order[i] = i;
    for (i = 1; i < n; i++) {                    /* insertion sort on ratio, descending */
        int cur = order[i];
        double cr = ratio(items, cur);
        j = i - 1;
        while (j >= 0 && ratio(items, order[j]) < cr) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = cur;
    }
    for (i = 0; i < n; i++) {
        int k = order[i];
        if (r->totalWeight + items[k].weight <= cap + EPS) {
            r->taken[k] = 1;
            r->totalWeight += items[k].weight;
            r->totalValue += items[k].price;
            r->itemCount++;
        }
    }
}

/* Greedy run is tiny, so repeat it many times to get a measurable time. */
void greedy_knapsack(const Item items[], int n, double capacity, KnapResult *r)
{
    const int reps = 2000;
    int k;
    clock_t start = clock();
    for (k = 0; k < reps; k++)
        greedy_core(items, n, capacity, r);
    r->timeUs = (double)(clock() - start) * 1e6 / CLOCKS_PER_SEC / reps;
}

/* ================= DIVIDE AND CONQUER ================= */
static long callCount;

/* Best value using items i..n-1 with 'remaining' kg of space.
 * Divide: item i is either rejected or selected -> two smaller subproblems.
 * Conquer: keep the larger result.
 * Recurrence: T(n) = 2T(n-1) + O(1)  ->  O(2^n). */
static int best_value(const Item items[], int i, int n, double remaining)
{
    int skip, take;
    callCount++;
    if (i == n) return 0;                              /* base case: no items left */
    skip = best_value(items, i + 1, n, remaining);     /* reject item i */
    if (items[i].weight <= remaining + EPS) {
        take = items[i].price + best_value(items, i + 1, n, remaining - items[i].weight);
        if (take > skip) return take;                  /* select item i */
    }
    return skip;
}

/* Use best_value again to find WHICH items make up the best answer. */
static void dc_core(const Item items[], int n, double cap, KnapResult *r)
{
    double remaining = cap;
    int i;
    memset(r->taken, 0, sizeof(r->taken));
    r->totalValue = 0; r->totalWeight = 0.0; r->itemCount = 0;

    callCount = 0;
    r->totalValue = best_value(items, 0, n, cap);
    r->steps = callCount;

    r->totalValue = 0;
    for (i = 0; i < n; i++) {
        if (items[i].weight <= remaining + EPS) {
            int take = items[i].price + best_value(items, i + 1, n, remaining - items[i].weight);
            int skip = best_value(items, i + 1, n, remaining);
            if (take > skip) {
                r->taken[i] = 1;
                remaining -= items[i].weight;
                r->totalWeight += items[i].weight;
                r->totalValue += items[i].price;
                r->itemCount++;
            }
        }
    }
}

void dc_knapsack(const Item items[], int n, double capacity, KnapResult *r)
{
    int reps = (n <= 12) ? 20 : 1;     /* small cases are too fast to time once */
    int k;
    clock_t start = clock();
    for (k = 0; k < reps; k++)
        dc_core(items, n, capacity, r);
    r->timeUs = (double)(clock() - start) * 1e6 / CLOCKS_PER_SEC / reps;
}

/* ================= Comparison and menu ================= */
static void print_selection(const char *title, const Item items[], int n, const KnapResult *r)
{
    int i;
    printf("  %s picks:", title);
    for (i = 0; i < n; i++)
        if (r->taken[i]) printf(" %s(%.1fkg,%d)", items[i].itemName, items[i].weight, items[i].price);
    printf("\n");
}

/* Returns 1 if greedy was optimal, 0 if not, -1 if D&C could not run. */
int knapsack_compare(const Item items[], int n, double capacity)
{
    KnapResult g, d;
    int optimal;

    printf("\nCapacity: %.1f kg | Items: %d\n", capacity, n);
    greedy_knapsack(items, n, capacity, &g);
    printf("%-22s %7s %9s %6s %10s %12s\n", "Algorithm", "Value", "Weight", "Items", "Time(us)", "Steps");
    printf("%-22s %7d %9.2f %6d %10.3f %12ld\n", "Greedy (value/weight)",
           g.totalValue, g.totalWeight, g.itemCount, g.timeUs, g.steps);

    if (n > DC_MAX_ITEMS) {
        printf("Recursive solver skipped: it is limited to %d items (O(2^n)).\n", DC_MAX_ITEMS);
        print_selection("Greedy", items, n, &g);
        return -1;
    }
    dc_knapsack(items, n, capacity, &d);
    printf("%-22s %7d %9.2f %6d %10.3f %12ld\n", "Divide & Conquer 0/1",
           d.totalValue, d.totalWeight, d.itemCount, d.timeUs, d.steps);

    optimal = (g.totalValue == d.totalValue);
    printf("Greedy optimal? %s", optimal ? "YES\n" : "NO");
    if (!optimal) printf(" (loses %d value)\n", d.totalValue - g.totalValue);
    print_selection("Greedy", items, n, &g);
    print_selection("D&C   ", items, n, &d);
    return optimal;
}

/* A small dataset where Greedy gives the wrong answer. Capacity = 20 kg.
 * Ratios: Potion 15, Sword 12.5, Mail 10, Herb 3.3.
 * Greedy: Potion+Sword+Herb = 170.  Best: Sword+Mail = 220. */
void load_knapsack_demo(Item items[], int *n, double *capacity)
{
    static const Item demo[4] = {
        {1, "Healing Potion", CAT_POTION,   RARITY_COMMON, 60,  4.0, 0},
        {2, "Steel Sword",    CAT_WEAPON,   RARITY_RARE,   100, 8.0, 40},
        {3, "Chain Mail",     CAT_ARMOR,    RARITY_RARE,   120, 12.0, 0},
        {4, "Herb",           CAT_MATERIAL, RARITY_COMMON, 10,  3.0, 0}
    };
    int i;
    for (i = 0; i < 4; i++) items[i] = demo[i];
    *n = 4;
    *capacity = 20.0;
}

void optimization_menu(const Item items[], int n)
{
    int choice;
    do {
        printf("\n--- INVENTORY OPTIMIZATION (carrying capacity) ---\n");
        printf("1. Optimize my inventory\n2. Demo where Greedy is not optimal\n0. Back\n");
        choice = read_int("Choose: ");
        if (choice == 1) {
            if (n == 0) {
                printf("Inventory is empty.\n");
            } else {
                double cap = read_double("Maximum carrying capacity (kg): ");
                if (cap <= 0) printf("Capacity must be positive.\n");
                else knapsack_compare(items, n, cap);
            }
        } else if (choice == 2) {
            Item demo[4]; int dn; double cap;
            load_knapsack_demo(demo, &dn, &cap);
            knapsack_compare(demo, dn, cap);
        }
    } while (choice != 0);
}
