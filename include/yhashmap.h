#ifndef YHASHMAP_H
#define YHASHMAP_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "yiterator.h"

#define HASHMAP_TABLE_SIZE 128
#define LOAD_FACTOR 0.75
#define YHASHMAP_OK 1
#define YHASHMAP_ERROR -1
#define CONTAINS_KEY 1
#define NOTCONTAINS_KEY 0
#define YHASHMAP_VALID 1
#define YHASHMAP_INVALID 0

// y_iterator *it = hashmap_iterator(&hashmap);
// y_hashmap_foreach(e, it)
// {
//     printf("key: %s, val:%d\n", *(char **)e->key, *(int *)e->value);
// }
#define y_hashmap_foreach(e, it) \
    for (entry *e = NULL;        \
         y_iterator_has_next(it) && (e = y_iterator_next(it));)

typedef struct entry
{
    void *key;
    void *value;
    struct entry *next; // 拉链法
} entry;

typedef size_t (*hash_f)(const void *data, size_t len);
typedef int (*compare_f)(const void *a, const void *b);

typedef struct y_hashmap
{
    entry **bucket; // entry *bucket[capacity];
    size_t capacity;
    size_t size;
    size_t mod_count;
    size_t key_element_size;
    size_t value_element_size;
    hash_f hash;
    compare_f compare;
} y_hashmap;

int y_hashmap_init_capacity(y_hashmap *map, size_t key_size, size_t value_size, size_t capacity, hash_f hash, compare_f compare);
int y_hashmap_init(y_hashmap *map, size_t key_size, size_t value_size, hash_f hash, compare_f compare);
int y_hashmap_put(y_hashmap *map, void *key, void *value);
void *y_hashmap_get(y_hashmap *map, const void *key);
// 判断k，v个数
size_t y_hashmap_getsize(y_hashmap *map);
// 1 contains, 0 not contains
int y_hashmap_contains_key(y_hashmap *map, void *key);
int y_hashmap_remove(y_hashmap *map, const void *key);
y_iterator *hashmap_iterator(y_hashmap *map);
int y_hashmap_clear(y_hashmap *map);
void y_free_hashmap(y_hashmap *map);

#endif