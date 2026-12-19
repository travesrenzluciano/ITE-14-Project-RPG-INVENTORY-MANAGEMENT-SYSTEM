/* sort.c - Insertion, Merge, Heap and Quick Sort with instrumentation.
 * All four sort the same Item array using one shared compare function, so
 * they can sort by ID, price, weight or attack power, ascending or descending.
 * "moves" = element copies (insertion/merge) or swaps (heap/quick). */
#include <time.h>
#include "engine.h"

/* Internal state (hidden from other modules: information hiding). */
static SortStats *cur;      /* where counters are recorded */
static int curKey;
static int curOrder;
static Item temp[SORT_MAX]; /* helper buffer for merge sort */

/* Value of the chosen key for one item. */
static double key_value(const Item *it)
{
    if (curKey == KEY_ID)     return it->itemID;
    if (curKey == KEY_PRICE)  return it->price;
    if (curKey == KEY_WEIGHT) return it->weight;
    return it->attackPower;
}

/* Compare two items. Returns <0, 0 or >0 so that "<0" always means
 * "a should come before b" in the requested order. Counts every call. */
static int compare(const Item *a, const Item *b)
{
    double x = key_value(a), y = key_value(b);
    int r = (x < y) ? -1 : (x > y) ? 1 : 0;
    cur->comparisons++;
    return (curOrder == ORDER_ASC) ? r : -r;
}

static void swap_items(Item a[], int i, int j)
{
    Item t;
    if (i == j) return;
    t = a[i]; a[i] = a[j]; a[j] = t;
    cur->moves++;
}

/* ---------- Insertion Sort (iterative) ---------- */
static void insertion_sort(Item a[], int n)
{
    int i, j;
    for (i = 1; i < n; i++) {
        Item key = a[i];
        j = i - 1;
        while (j >= 0 && compare(&a[j], &key) > 0) {
            a[j + 1] = a[j];          /* shift larger item to the right */
            cur->moves++;
            j--;
        }
        if (j + 1 != i) {
            a[j + 1] = key;
            cur->moves++;
        }
    }
}

/* ---------- Merge Sort (recursive, divide and conquer) ---------- */
static void merge(Item a[], int lo, int mid, int hi)
{
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        if (compare(&a[i], &a[j]) <= 0) temp[k++] = a[i++];   /* <= keeps it stable */
        else                            temp[k++] = a[j++];
        cur->moves++;
    }
    while (i <= mid) { temp[k++] = a[i++]; cur->moves++; }
    while (j <= hi)  { temp[k++] = a[j++]; cur->moves++; }
    for (k = lo; k <= hi; k++) { a[k] = temp[k]; cur->moves++; }
}

static void merge_sort_rec(Item a[], int lo, int hi)
{
    int mid;
    if (lo >= hi) return;                 /* base case: 0 or 1 element */
    mid = lo + (hi - lo) / 2;
    merge_sort_rec(a, lo, mid);           /* divide */
    merge_sort_rec(a, mid + 1, hi);
    merge(a, lo, mid, hi);                /* combine */
}

/* ---------- Heap Sort (iterative) ---------- */
/* Push a[root] down until the heap property holds. "size" = heap size. */
static void sift_down(Item a[], int root, int size)
{
    while (2 * root + 1 < size) {
        int child = 2 * root + 1;                       /* left child */
        if (child + 1 < size && compare(&a[child], &a[child + 1]) < 0)
            child++;                                    /* right child is bigger */
        if (compare(&a[root], &a[child]) < 0) {
            swap_items(a, root, child);
            root = child;
        } else {
            return;
        }
    }
}

static void heap_sort(Item a[], int n)
{
    int i;
    for (i = n / 2 - 1; i >= 0; i--)    /* build max-heap */
        sift_down(a, i, n);
    for (i = n - 1; i > 0; i--) {       /* move max to the end, shrink heap */
        swap_items(a, 0, i);
        sift_down(a, 0, i);
    }
}

/* ---------- Quick Sort (recursive) ---------- */
/* Lomuto partition with the last element as pivot. */
static int partition(Item a[], int lo, int hi)
{
    Item pivot = a[hi];
    int i = lo - 1, j;
    for (j = lo; j < hi; j++) {
        if (compare(&a[j], &pivot) <= 0) {
            i++;
            swap_items(a, i, j);
        }
    }
    swap_items(a, i + 1, hi);
    return i + 1;
}

static void quick_sort_rec(Item a[], int lo, int hi)
{
    if (lo < hi) {
        int p = partition(a, lo, hi);
        quick_sort_rec(a, lo, p - 1);
        quick_sort_rec(a, p + 1, hi);
    }
}

/* ---------- Public interface ---------- */
void sort_items(Item a[], int n, int algo, int key, int order, SortStats *st)
{
    clock_t start;
    st->comparisons = 0;
    st->moves = 0;
    st->timeMs = 0.0;
    if (n <= 1 || n > SORT_MAX) return;

    cur = st; curKey = key; curOrder = order;
    start = clock();
    if      (algo == ALGO_INSERTION) insertion_sort(a, n);
    else if (algo == ALGO_MERGE)     merge_sort_rec(a, 0, n - 1);
    else if (algo == ALGO_HEAP)      heap_sort(a, n);
    else                             quick_sort_rec(a, 0, n - 1);
    st->timeMs = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

const char *sort_algo_name(int algo)
{
    if (algo == ALGO_INSERTION) return "Insertion Sort";
    if (algo == ALGO_MERGE)     return "Merge Sort";
    if (algo == ALGO_HEAP)      return "Heap Sort";
    return "Quick Sort";
}

/* Verification helper used by the tests. */
int is_sorted_by_key(const Item a[], int n, int key, int order)
{
    static SortStats dummy;   /* counters are ignored here */
    int i;
    cur = &dummy; curKey = key; curOrder = order;
    for (i = 1; i < n; i++)
        if (compare(&a[i - 1], &a[i]) > 0)
            return 0;
    return 1;
}
