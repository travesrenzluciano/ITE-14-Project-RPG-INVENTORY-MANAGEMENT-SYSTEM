/* main.c - Menu, inventory storage (fixed array) and console helpers.
 * The inventory array and the "sorted by ID" flag are private to this file;
 * other modules only receive them as function arguments. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"

static Item inventory[MAX_ITEMS];
static int inventoryCount = 0;
static int sortedById = 1;     /* 1 = array is in ascending ID order (empty counts as sorted) */

static const Item SAMPLE_ITEMS[10] = {
    {105, "Iron Sword",         CAT_WEAPON,   RARITY_COMMON,    100, 5.0, 12},
    {102, "Healing Potion",     CAT_POTION,   RARITY_COMMON,     30, 0.5, 0},
    {110, "Dragon Blade",       CAT_WEAPON,   RARITY_LEGENDARY, 2500, 8.0, 95},
    {101, "Leather Armor",      CAT_ARMOR,    RARITY_COMMON,     80, 6.0, 0},
    {108, "Mithril Chestplate", CAT_ARMOR,    RARITY_EPIC,     1200, 10.0, 0},
    {103, "Iron Ore",           CAT_MATERIAL, RARITY_COMMON,     15, 3.0, 0},
    {107, "Elixir of Life",     CAT_POTION,   RARITY_RARE,      400, 0.8, 0},
    {104, "Steel Axe",          CAT_WEAPON,   RARITY_RARE,      350, 7.5, 40},
    {109, "Dragon Scale",       CAT_MATERIAL, RARITY_EPIC,      900, 2.0, 0},
    {106, "Magic Staff",        CAT_WEAPON,   RARITY_EPIC,      800, 4.0, 60}
};

/* ---------- Names and display ---------- */
const char *category_name(int c)
{
    static const char *names[CAT_COUNT] = {"Weapon", "Armor", "Potion", "Material"};
    return (c >= 0 && c < CAT_COUNT) ? names[c] : "?";
}

const char *rarity_name(int r)
{
    static const char *names[RARITY_COUNT] = {"Common", "Rare", "Epic", "Legendary"};
    return (r >= 0 && r < RARITY_COUNT) ? names[r] : "?";
}

void print_item_header(void)
{
    printf("%-6s %-20s %-9s %-10s %7s %8s %6s\n",
           "ID", "Name", "Category", "Rarity", "Price", "Weight", "Attack");
    printf("------------------------------------------------------------------\n");
}

void print_item(const Item *it)
{
    printf("%-6d %-20.20s %-9s %-10s %7d %8.2f %6d\n", it->itemID, it->itemName,
           category_name(it->category), rarity_name(it->rarity),
           it->price, it->weight, it->attackPower);
}

void print_items(const Item items[], int n)
{
    int i;
    print_item_header();
    for (i = 0; i < n; i++) print_item(&items[i]);
}

/* ---------- Safe input helpers ---------- */
void read_line(const char *prompt, char *buf, int size)
{
    int len;
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {      /* end of input: quit cleanly */
        printf("\nEnd of input. Goodbye.\n");
        exit(0);
    }
    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
}

int read_int(const char *prompt)
{
    char line[64];
    int value;
    for (;;) {
        read_line(prompt, line, sizeof(line));
        if (sscanf(line, "%d", &value) == 1) return value;
        printf("Please enter a whole number.\n");
    }
}

double read_double(const char *prompt)
{
    char line[64];
    double value;
    for (;;) {
        read_line(prompt, line, sizeof(line));
        if (sscanf(line, "%lf", &value) == 1) return value;
        printf("Please enter a number.\n");
    }
}

static int read_choice(const char *prompt, int lo, int hi)
{
    int v;
    do {
        v = read_int(prompt);
        if (v < lo || v > hi) printf("Choose a number from %d to %d.\n", lo, hi);
    } while (v < lo || v > hi);
    return v;
}

/* ---------- Inventory operations ---------- */
/* Returns 1 = added, 0 = inventory full, -1 = duplicate ID. */
static int inventory_add(const Item *it)
{
    if (inventoryCount >= MAX_ITEMS) return 0;
    if (hash_search(it->itemID, NULL)) return -1;    /* O(1) duplicate check via hash */

    if (inventoryCount > 0 && inventory[inventoryCount - 1].itemID > it->itemID)
        sortedById = 0;                              /* new ID breaks ascending order */
    inventory[inventoryCount++] = *it;
    hash_insert(it);                                 /* keep hash table in sync */
    return 1;
}

int inventory_remove_by_id(int id)
{
    long comparisons = 0;
    const char *algo;
    int i, idx = smart_search_by_id(inventory, inventoryCount, id, sortedById, &comparisons, &algo);

    if (idx < 0) return 0;
    for (i = idx; i < inventoryCount - 1; i++)       /* close the gap */
        inventory[i] = inventory[i + 1];
    inventoryCount--;
    hash_delete(id);                                 /* keep hash table in sync */
    return 1;                                        /* removal keeps sorted order */
}

void rebuild_hash_from_inventory(void)
{
    hash_init(DEFAULT_BUCKETS);
    hash_rebuild(inventory, inventoryCount);
}

/* ---------- Menu actions ---------- */
static void add_item_menu(void)
{
    int choice = 0, i;
    printf("\n1. Add one item\n2. Load 10 sample items\n");
    choice = read_choice("Choose: ", 1, 2);

    if (choice == 2) {
        int added = 0;
        for (i = 0; i < 10; i++)
            if (inventory_add(&SAMPLE_ITEMS[i]) == 1) added++;
        printf("%d sample items added.\n", added);
        return;
    }

    if (inventoryCount >= MAX_ITEMS) {
        printf("Inventory is full (%d items). Delete something first.\n", MAX_ITEMS);
        return;
    }
    {
        Item it;
        char line[128];
        it.itemID = read_int("Item ID (positive, unique): ");
        if (it.itemID <= 0) { printf("ID must be positive.\n"); return; }
        if (hash_search(it.itemID, NULL)) { printf("That ID already exists.\n"); return; }
        read_line("Name: ", line, sizeof(line));
        if (line[0] == '\0') { printf("Name cannot be empty.\n"); return; }
        strncpy(it.itemName, line, NAME_LEN - 1);
        it.itemName[NAME_LEN - 1] = '\0';
        it.category = read_choice("Category (1 Weapon, 2 Armor, 3 Potion, 4 Material): ", 1, 4) - 1;
        it.rarity = read_choice("Rarity (1 Common, 2 Rare, 3 Epic, 4 Legendary): ", 1, 4) - 1;
        it.price = read_int("Price: ");
        it.weight = read_double("Weight (kg): ");
        it.attackPower = read_int("Attack power (0 if none): ");
        if (it.price < 0 || it.weight <= 0 || it.attackPower < 0) {
            printf("Price/attack cannot be negative and weight must be above 0.\n");
            return;
        }
        printf(inventory_add(&it) == 1 ? "Item added.\n" : "Could not add item.\n");
    }
}

static void view_inventory_menu(void)
{
    int choice, i;
    double totalWeight = 0;
    long totalValue = 0;

    printf("\n1. View all items\n2. Find valuable items\n");
    choice = read_choice("Choose: ", 1, 2);
    if (inventoryCount == 0) { printf("Inventory is empty.\n"); return; }

    for (i = 0; i < inventoryCount; i++) {
        totalWeight += inventory[i].weight;
        totalValue += inventory[i].price;
    }
    if (choice == 1) {
        print_items(inventory, inventoryCount);
        printf("Items: %d/%d | Total weight: %.2f kg | Total value: %ld\n",
               inventoryCount, MAX_ITEMS, totalWeight, totalValue);
    } else {
        int minPrice = read_int("Show items worth at least: ");
        int found = 0;
        print_item_header();
        for (i = 0; i < inventoryCount; i++)
            if (inventory[i].price >= minPrice) { print_item(&inventory[i]); found++; }
        printf("%d valuable item(s) found.\n", found);
    }
}

static void delete_item_menu(void)
{
    int id;
    if (inventoryCount == 0) { printf("Inventory is empty.\n"); return; }
    id = read_int("Item ID to delete: ");
    printf(inventory_remove_by_id(id) ? "Item deleted.\n" : "Item ID not found.\n");
}

static void sort_menu(void)
{
    SortStats st;
    int algo, key, order;

    if (inventoryCount == 0) { printf("Inventory is empty.\n"); return; }
    printf("\nAlgorithm: 1 Insertion, 2 Merge, 3 Heap, 4 Quick\n");
    algo = read_choice("Choose: ", 1, 4);
    printf("Sort by: 1 ID, 2 Price, 3 Weight, 4 Attack Power\n");
    key = read_choice("Choose: ", 1, 4);
    printf("Order: 1 Ascending, 2 Descending\n");
    order = read_choice("Choose: ", 1, 2);

    sort_items(inventory, inventoryCount, algo, key, order, &st);
    sortedById = (key == KEY_ID && order == ORDER_ASC);   /* binary search needs ascending IDs */

    print_items(inventory, inventoryCount);
    printf("%s | comparisons: %ld | swaps/moves: %ld | time: %.3f ms\n",
           sort_algo_name(algo), st.comparisons, st.moves, st.timeMs);
}

static void show_menu(void)
{
    printf("\n========================================\n");
    printf("        RPG INVENTORY MANAGEMENT\n");
    printf("========================================\n");
    printf("1. Add Item\n2. View Inventory\n3. Search Item\n4. Sort Inventory\n");
    printf("5. Delete Item\n6. Hash Table Operations\n7. Inventory Optimization\n");
    printf("8. Algorithm Performance Testing\n9. Exit\n");
}

int main(void)
{
    int choice;
    hash_init(DEFAULT_BUCKETS);
    do {
        show_menu();
        choice = read_int("Choose an option: ");
        switch (choice) {
            case 1: add_item_menu(); break;
            case 2: view_inventory_menu(); break;
            case 3: search_menu(inventory, inventoryCount, sortedById); break;
            case 4: sort_menu(); break;
            case 5: delete_item_menu(); break;
            case 6: hash_menu(); rebuild_hash_from_inventory(); break;
            case 7: optimization_menu(inventory, inventoryCount); break;
            case 8: bench_menu(); rebuild_hash_from_inventory(); break;
            case 9: printf("Goodbye, adventurer!\n"); break;
            default: printf("Invalid option.\n");
        }
    } while (choice != 9);
    return 0;
}
