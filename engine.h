/* engine.h - shared types, constants and function declarations.
 * Every .c file includes this header, so it is the "contract" between modules. */
#ifndef ENGINE_H
#define ENGINE_H

/* ---------- Constants ---------- */
#define MAX_ITEMS        100    /* inventory capacity (fixed-size array)          */
#define SORT_MAX         5000   /* largest array the sorting module can handle    */
#define NAME_LEN         32
#define BINARY_THRESHOLD 16     /* below this size, linear search is just as good */
#define HASH_MAX_BUCKETS 4096
#define DEFAULT_BUCKETS  211    /* bucket count used for the real inventory       */
#define DC_MAX_ITEMS     22     /* recursive knapsack is O(2^n): keep n small     */

/* ---------- Enumerations ---------- */
enum { CAT_WEAPON, CAT_ARMOR, CAT_POTION, CAT_MATERIAL, CAT_COUNT };
enum { RARITY_COMMON, RARITY_RARE, RARITY_EPIC, RARITY_LEGENDARY, RARITY_COUNT };
enum { KEY_ID = 1, KEY_PRICE, KEY_WEIGHT, KEY_ATTACK };      /* sort keys       */
enum { ORDER_ASC = 1, ORDER_DESC = 2 };
enum { ALGO_INSERTION = 1, ALGO_MERGE, ALGO_HEAP, ALGO_QUICK };

/* ---------- Data model ---------- */
typedef struct {
    int    itemID;              /* unique ID                      */
    char   itemName[NAME_LEN];
    int    category;            /* CAT_*                          */
    int    rarity;              /* RARITY_*                       */
    int    price;               /* selling value                  */
    double weight;              /* kg                             */
    int    attackPower;         /* 0 when not applicable          */
} Item;

/* ---------- Instrumentation records ---------- */
typedef struct { long comparisons; long moves; double timeMs; } SortStats;
typedef struct { long inserts; long deletes; long collisions;
                 long searches; long nodesVisited; } HashStats;
typedef struct {
    int    totalValue;
    double totalWeight;
    int    itemCount;
    char   taken[MAX_ITEMS];    /* taken[i] == 1 -> item i was selected */
    long   steps;               /* recursive calls (D&C) or items examined (greedy) */
    double timeUs;              /* average microseconds per run */
} KnapResult;

/* ---------- main.c: display, input helpers, inventory sync ---------- */
const char *category_name(int c);
const char *rarity_name(int r);
void   print_item_header(void);
void   print_item(const Item *it);
void   print_items(const Item items[], int n);
int    read_int(const char *prompt);
double read_double(const char *prompt);
void   read_line(const char *prompt, char *buf, int size);
int    inventory_remove_by_id(int id);     /* removes from array AND hash table */
void   rebuild_hash_from_inventory(void);  /* re-synchronise hash with array    */

/* ---------- search.c ---------- */
int  linear_search_by_id(const Item items[], int n, int id, long *comparisons);
int  binary_search_by_id(const Item items[], int n, int id, long *comparisons);
int  is_sorted_by_id(const Item items[], int n);
int  smart_search_by_id(const Item items[], int n, int id, int sortedById,
                        long *comparisons, const char **algoUsed);
void search_menu(const Item items[], int n, int sortedById);

/* ---------- sort.c ---------- */
void        sort_items(Item a[], int n, int algo, int key, int order, SortStats *st);
const char *sort_algo_name(int algo);
int         is_sorted_by_key(const Item a[], int n, int key, int order);

/* ---------- hash.c ---------- */
void   hash_init(int buckets);
int    hash_insert(const Item *item);               /* 1 = inserted, 0 = duplicate */
int    hash_search(int id, Item *out);              /* 1 = found                   */
int    hash_delete(int id);                         /* 1 = deleted                 */
void   hash_rebuild(const Item items[], int n);
int    hash_count(void);
int    hash_bucket_count(void);
double hash_load_factor(void);
int    hash_used_buckets(void);
int    hash_longest_chain(void);
void   hash_get_stats(HashStats *out);
void   hash_reset_stats(void);
void   hash_print_table(int maxLines);
void   hash_menu(void);

/* ---------- optimization.c ---------- */
void greedy_knapsack(const Item items[], int n, double capacity, KnapResult *r);
void dc_knapsack(const Item items[], int n, double capacity, KnapResult *r);
int  knapsack_compare(const Item items[], int n, double capacity);
void load_knapsack_demo(Item items[], int *n, double *capacity);
void optimization_menu(const Item items[], int n);

/* ---------- bench.c ---------- */
void bench_menu(void);
void bench_hash_load_factors(void);
void bench_hash_collision_demo(void);

#endif
