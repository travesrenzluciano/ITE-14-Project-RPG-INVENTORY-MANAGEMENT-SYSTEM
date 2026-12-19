/* search.c - Linear Search, Binary Search and the runtime decision function. */
#include <stdio.h>
#include "engine.h"

/* Linear search: check every item from the start. Works on unsorted data.
 * Returns the index of the FIRST match, or -1 if the ID is missing.
 * (Empty inventory: the loop never runs, so -1 is returned.) */
int linear_search_by_id(const Item items[], int n, int id, long *comparisons)
{
    int i;
    for (i = 0; i < n; i++) {
        (*comparisons)++;
        if (items[i].itemID == id)
            return i;
    }
    return -1;
}

/* Returns 1 if IDs are in ascending (non-decreasing) order. */
int is_sorted_by_id(const Item items[], int n)
{
    int i;
    for (i = 1; i < n; i++)
        if (items[i - 1].itemID > items[i].itemID)
            return 0;
    return 1;
}

/* Binary search: PRECONDITION - items are sorted by ID ascending.
 * When the middle matches we keep searching to the left, so with duplicate
 * IDs we always return the FIRST occurrence (same answer as linear search). */
int binary_search_by_id(const Item items[], int n, int id, long *comparisons)
{
    int low = 0, high = n - 1, result = -1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        (*comparisons)++;
        if (items[mid].itemID == id) {
            result = mid;          /* remember it, look for an earlier one */
            high = mid - 1;
        } else if (items[mid].itemID < id) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return result;
}

/* Runtime decision framework.
 * sortedById is a flag kept by main.c, so this decision costs O(1).
 *   - unsorted inventory            -> Linear Search (Binary would be WRONG)
 *   - sorted but tiny (< threshold) -> Linear Search (no real benefit)
 *   - sorted and large              -> Binary Search
 * The threshold is justified by the numbers printed in bench.c. */
int smart_search_by_id(const Item items[], int n, int id, int sortedById,
                       long *comparisons, const char **algoUsed)
{
    if (n == 0) {
        *algoUsed = "None (inventory is empty)";
        return -1;
    }
    if (sortedById && n >= BINARY_THRESHOLD) {
        *algoUsed = "Binary Search";
        return binary_search_by_id(items, n, id, comparisons);
    }
    *algoUsed = sortedById ? "Linear Search (sorted but small)"
                           : "Linear Search (unsorted data)";
    return linear_search_by_id(items, n, id, comparisons);
}

/* Menu: let the player search by ID using the algorithm of their choice. */
void search_menu(const Item items[], int n, int sortedById)
{
    int choice, id, idx;
    long comparisons = 0;
    const char *algo = "";

    if (n == 0) {
        printf("Inventory is empty - nothing to search.\n");
        return;
    }
    printf("\n1. Automatic (decision framework)\n2. Linear Search\n3. Binary Search\n");
    choice = read_int("Choose: ");
    id = read_int("Item ID to find: ");

    if (choice == 2) {
        algo = "Linear Search";
        idx = linear_search_by_id(items, n, id, &comparisons);
    } else if (choice == 3) {
        if (!sortedById) {       /* never run binary search on unsorted data */
            printf("Inventory is NOT sorted by ID (ascending). Sort it first.\n");
            return;
        }
        algo = "Binary Search";
        idx = binary_search_by_id(items, n, id, &comparisons);
    } else {
        idx = smart_search_by_id(items, n, id, sortedById, &comparisons, &algo);
    }

    printf("Algorithm used: %s | comparisons: %ld\n", algo, comparisons);
    if (idx < 0) {
        printf("Item ID %d was not found.\n", id);
    } else {
        print_item_header();
        print_item(&items[idx]);
    }
}
