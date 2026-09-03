#ifndef YHASHSET_H
#define YHASHSET_H
#include "yhashmap.h"

typedef y_hashmap y_hashset;

static inline int y_hashset_init_capacity(y_hashset *set, size_t key_size, size_t capacity, hash_f hash, compare_f compare)
{
    return y_hashmap_init_capacity(set, key_size, 1, capacity, hash, compare);
}

static inline int y_hashset_init(y_hashset *set, size_t key_size, hash_f hash, compare_f compare)
{
    return y_hashset_init_capacity(set, key_size, HASHMAP_TABLE_SIZE, hash, compare);
}

static inline int y_hashset_insert(y_hashset *set, void *key)
{
    char dummy = 0;
    return y_hashmap_put(set, key, &dummy);
}

static inline size_t y_hashset_getsize(y_hashset *set)
{
    return y_hashmap_getsize(set);
}

static inline int y_hashset_contains(y_hashset *set, void *key)
{
    return y_hashmap_contains_key(set, key);
}
static inline int y_hashset_remove(y_hashset *set, const void *key)
{
    return y_hashmap_remove(set, key);
}

static inline int y_hashset_clear(y_hashset *set)
{
    return y_hashmap_clear(set);
}
static inline void y_free_hashset(y_hashset *set)
{
    return y_free_hashmap(set);
}

#endif