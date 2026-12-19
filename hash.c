/* hash.c - Hash table with separate chaining (linked lists).
 * Key = itemID. Hash function = itemID % number_of_buckets (division method).
 * Collisions: two IDs that land in the same bucket are stored in a linked
 * list; new nodes are added at the head of the list. */
#include <stdio.h>
#include <stdlib.h>
#include "engine.h"

typedef struct Node {
    Item item;
    struct Node *next;
} Node;

/* The table itself is private to this file (information hiding). */
static Node *table[HASH_MAX_BUCKETS];
static int bucketCount = DEFAULT_BUCKETS;
static int itemCount = 0;
static HashStats stats;

static int hash_function(int id)
{
    if (id < 0) id = -id;
    return id % bucketCount;
}

/* Free every node and empty every bucket. */
static void free_all(void)
{
    int b;
    for (b = 0; b < HASH_MAX_BUCKETS; b++) {
        Node *cur = table[b];
        while (cur != NULL) {
            Node *next = cur->next;
            free(cur);
            cur = next;
        }
        table[b] = NULL;
    }
    itemCount = 0;
}

void hash_reset_stats(void)
{
    stats.inserts = stats.deletes = stats.collisions = 0;
    stats.searches = stats.nodesVisited = 0;
}

/* Empty the table and choose a new number of buckets. */
void hash_init(int buckets)
{
    free_all();
    if (buckets < 1) buckets = 1;
    if (buckets > HASH_MAX_BUCKETS) buckets = HASH_MAX_BUCKETS;
    bucketCount = buckets;
    hash_reset_stats();
}

/* Insert: reject duplicate IDs; count a collision if the bucket is not empty. */
int hash_insert(const Item *item)
{
    int idx = hash_function(item->itemID);
    Node *cur = table[idx];
    Node *node;

    while (cur != NULL) {                    /* duplicate check */
        if (cur->item.itemID == item->itemID) return 0;
        cur = cur->next;
    }
    node = (Node *)malloc(sizeof(Node));
    if (node == NULL) return 0;
    node->item = *item;
    if (table[idx] != NULL) stats.collisions++;
    node->next = table[idx];                 /* insert at head of the chain */
    table[idx] = node;
    itemCount++;
    stats.inserts++;
    return 1;
}

/* Search: walk the chain of the bucket, counting visited nodes. */
int hash_search(int id, Item *out)
{
    Node *cur = table[hash_function(id)];
    stats.searches++;
    while (cur != NULL) {
        stats.nodesVisited++;
        if (cur->item.itemID == id) {
            if (out != NULL) *out = cur->item;
            return 1;
        }
        cur = cur->next;
    }
    return 0;
}

/* Delete: unlink the node (head or middle/tail) and free it. */
int hash_delete(int id)
{
    int idx = hash_function(id);
    Node *cur = table[idx];
    Node *prev = NULL;

    while (cur != NULL) {
        if (cur->item.itemID == id) {
            if (prev == NULL) table[idx] = cur->next;   /* deleting the head */
            else              prev->next = cur->next;
            free(cur);
            itemCount--;
            stats.deletes++;
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}

/* Keep the table in sync with the inventory array. */
void hash_rebuild(const Item items[], int n)
{
    int i;
    hash_init(bucketCount);
    for (i = 0; i < n; i++)
        hash_insert(&items[i]);
    hash_reset_stats();
}

int    hash_count(void)        { return itemCount; }
int    hash_bucket_count(void) { return bucketCount; }
double hash_load_factor(void)  { return (double)itemCount / bucketCount; }

int hash_used_buckets(void)
{
    int b, used = 0;
    for (b = 0; b < bucketCount; b++)
        if (table[b] != NULL) used++;
    return used;
}

int hash_longest_chain(void)
{
    int b, longest = 0;
    for (b = 0; b < bucketCount; b++) {
        int len = 0;
        Node *cur;
        for (cur = table[b]; cur != NULL; cur = cur->next) len++;
        if (len > longest) longest = len;
    }
    return longest;
}

void hash_get_stats(HashStats *out) { *out = stats; }

/* Show non-empty buckets and the IDs chained in them. */
void hash_print_table(int maxLines)
{
    int b, shown = 0;
    for (b = 0; b < bucketCount && shown < maxLines; b++) {
        Node *cur = table[b];
        if (cur == NULL) continue;
        printf("  bucket %4d: ", b);
        while (cur != NULL) {
            printf("[%d]", cur->item.itemID);
            if (cur->next != NULL) printf(" -> ");
            cur = cur->next;
        }
        printf("\n");
        shown++;
    }
    if (shown == 0) printf("  (table is empty)\n");
}

/* Menu for the player: every change goes through main.c so the array and the
 * hash table never get out of sync. */
void hash_menu(void)
{
    int choice;
    do {
        HashStats s;
        printf("\n--- HASH TABLE OPERATIONS ---\n");
        printf("1. Search by ID (hash lookup)\n2. Delete by ID (inventory + hash)\n");
        printf("3. Show table\n4. Show statistics\n5. Collision demo\n");
        printf("6. Load factor experiment\n0. Back\n");
        choice = read_int("Choose: ");

        if (choice == 1) {
            Item found;
            int id = read_int("Item ID: ");
            hash_reset_stats();
            if (hash_search(id, &found)) {
                print_item_header();
                print_item(&found);
            } else {
                printf("Item ID %d not found.\n", id);
            }
            hash_get_stats(&s);
            printf("Nodes visited in chain: %ld\n", s.nodesVisited);
        } else if (choice == 2) {
            int id = read_int("Item ID to delete: ");
            printf(inventory_remove_by_id(id) ? "Deleted from inventory and hash table.\n"
                                              : "Item ID not found.\n");
        } else if (choice == 3) {
            hash_print_table(30);
        } else if (choice == 4) {
            hash_get_stats(&s);
            printf("Items: %d | Buckets: %d | Load factor: %.2f\n",
                   itemCount, bucketCount, hash_load_factor());
            printf("Used buckets: %d | Longest chain: %d\n",
                   hash_used_buckets(), hash_longest_chain());
            printf("Collisions: %ld | Searches: %ld | Nodes visited: %ld\n",
                   s.collisions, s.searches, s.nodesVisited);
        } else if (choice == 5) {
            bench_hash_collision_demo();
            rebuild_hash_from_inventory();
        } else if (choice == 6) {
            bench_hash_load_factors();
            rebuild_hash_from_inventory();
        }
    } while (choice != 0);
}
