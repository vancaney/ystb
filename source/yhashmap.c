#include "yhashmap.h"

static inline int y_hashmap_valid(const y_hashmap *map)
{
    if (map == NULL)
        return YHASHMAP_INVALID;

    if (map->size > map->capacity)
        return YHASHMAP_INVALID;

    if (map->key_element_size == 0 || map->value_element_size == 0)
        return YHASHMAP_INVALID;
    if (map->capacity > 0 && map->bucket == NULL)
        return YHASHMAP_INVALID;

    if (map->capacity == 0 && map->bucket != NULL)
        return YHASHMAP_INVALID;

    return YHASHMAP_VALID;
}

static inline size_t y_hash_fnv1a(const void *data, size_t len)
{
    const unsigned char *p = data;

    uint64_t hash = 14695981039346656037ULL;

    for (size_t i = 0; i < len; i++)
    {
        hash ^= p[i];
        hash *= 1099511628211ULL;
    }

    return hash;
}

static inline int y_hashmap_resize(y_hashmap *map)
{
    if (y_hashmap_valid(map) == YHASHMAP_INVALID)
        return YHASHMAP_ERROR;
    size_t new_capacity;

    if (map->capacity == 0)
    {
        new_capacity = HASHMAP_TABLE_SIZE;
    }
    else
    {
        // 防止溢出
        if (map->capacity > SIZE_MAX / 2)
            return YHASHMAP_ERROR;
        new_capacity = map->capacity * 2;
    }
    entry **new_bucket = calloc(new_capacity, sizeof(entry *));
    if (new_bucket == NULL)
        return YHASHMAP_ERROR;
    for (size_t i = 0; i < map->capacity; i++)
    {
        entry *current = map->bucket[i];
        while (current)
        {
            entry *next = current->next;

            size_t index = map->hash(current->key, map->key_element_size) % new_capacity;
            current->next = new_bucket[index];
            new_bucket[index] = current;

            current = next;
        }
    }
    free(map->bucket);

    map->bucket = new_bucket;
    map->capacity = new_capacity;

    return YHASHMAP_OK;
}

// y_iterator *it = hashmap_iterator(&hashmap);
// while (y_iterator_has_next(it))
// {
//     entry *e = y_iterator_next(it);
//     printf("key: %s, val:%d\n", *(char **)e->key, *(int *)e->value);
//     if (strcmp(*(char **)e->key, "two") == 0)
//         printf("res:%d\n", y_iterator_remove(it));
// }
typedef struct
{
    size_t bucket_index;
    entry **current_link;
    entry **last_link;

    entry *last_returned;

    size_t expected_mod_count;
} y_hashmap_iterator_state;

static int y_hashmap_iterator_has_next(y_iterator *it)
{
    if (it == NULL ||
        it->container == NULL ||
        it->state == NULL)
    {
        return YITERATOR_ERROR;
    }
    y_hashmap *map = it->container;
    y_hashmap_iterator_state *state = it->state;
    if (map->mod_count != state->expected_mod_count)
        return YITERATOR_MODIFIED;

    return state->current_link != NULL && *state->current_link != NULL;
}

static void *y_hashmap_iterator_next(y_iterator *it)
{
    if (it == NULL ||
        it->container == NULL ||
        it->state == NULL)
    {
        return NULL;
    }
    y_hashmap *map = it->container;
    y_hashmap_iterator_state *state = it->state;
    if (state->expected_mod_count != map->mod_count)
        return NULL;
    if (state->current_link == NULL)
        return NULL;
    entry *result = *(entry **)state->current_link;
    if (result == NULL)
        return NULL;

    state->last_link = state->current_link;
    state->last_returned = result;
    if (result->next != NULL)
    {
        state->current_link = &result->next;
        return result;
    }
    /*
     * 当前 bucket 结束，
     * 找下一个非空 bucket
     */
    state->bucket_index++;
    state->current_link = NULL;
    while (state->bucket_index < map->capacity)
    {
        if (map->bucket[state->bucket_index] != NULL)
        {
            state->current_link = &map->bucket[state->bucket_index];
            break;
        }
        state->bucket_index++;
    }
    return result;
}

static int y_hashmap_iterator_remove(y_iterator *it)
{
    if (it == NULL ||
        it->container == NULL ||
        it->state == NULL)
    {
        return YITERATOR_ERROR;
    }
    y_hashmap *map = it->container;
    y_hashmap_iterator_state *state = it->state;

    if (state->expected_mod_count != map->mod_count)
        return YITERATOR_MODIFIED;

    if (state->last_returned == NULL || state->last_link == NULL)
    {
        return YITERATOR_ERROR;
    }
    entry *removed = state->last_returned;

    if (state->current_link == &removed->next)
        state->current_link = state->last_link;

    *state->last_link = removed->next;
    free(removed->key);
    free(removed->value);
    free(removed);

    map->size--;
    map->mod_count++;

    state->expected_mod_count = map->mod_count;
    //  防止连续remove
    state->last_returned = NULL;
    state->last_link = NULL;

    return YITERATOR_OK;
}

static void y_hashmap_iterator_destroy(y_iterator *it)
{
    if (it == NULL)
        return;

    free(it->state);
    free(it);
}

y_iterator *hashmap_iterator(y_hashmap *map)
{
    if (y_hashmap_valid(map) == YHASHMAP_INVALID)
        return NULL;
    y_iterator *it = malloc(sizeof(y_iterator));
    if (it == NULL)
        return NULL;
    y_hashmap_iterator_state *state = malloc(sizeof(y_hashmap_iterator_state));
    if (state == NULL)
    {
        free(it);
        return NULL;
    }
    *state = (y_hashmap_iterator_state){
        .bucket_index = 0,
        .current_link = NULL,
        .last_link = NULL,
        .last_returned = NULL,
        .expected_mod_count = map->mod_count};

    while (state->bucket_index < map->capacity)
    {
        if (map->bucket[state->bucket_index] != NULL)
        {
            state->current_link = &(map->bucket[state->bucket_index]);
            break;
        }
        state->bucket_index++;
    }
    it->container = map;
    it->state = state;

    it->has_next = y_hashmap_iterator_has_next;
    it->next = y_hashmap_iterator_next;
    it->remove = y_hashmap_iterator_remove;
    it->destroy = y_hashmap_iterator_destroy;

    return it;
}

int y_hashmap_init_capacity(y_hashmap *map, size_t key_size, size_t value_size, size_t capacity, hash_f hash, compare_f compare)
{
    if (map == NULL || compare == NULL)
        return YHASHMAP_ERROR;
    if (capacity != 0 && capacity > SIZE_MAX / sizeof(entry *))
        return YHASHMAP_ERROR;
    if (key_size == 0 || value_size == 0)
        return YHASHMAP_ERROR;
    if (capacity == 0)
    {
        map->bucket = NULL;
    }
    else
    {
        map->bucket = calloc(capacity, sizeof(entry *)); // 直接初始化为NULL
        if (map->bucket == NULL)
            return YHASHMAP_ERROR;
    }

    map->capacity = capacity;
    map->size = 0;
    map->mod_count = 0;
    map->key_element_size = key_size;
    map->value_element_size = value_size;
    if (hash == NULL)
        map->hash = &y_hash_fnv1a;
    else
        map->hash = hash;
    map->compare = compare;
    return YHASHMAP_OK;
}

int y_hashmap_init(y_hashmap *map, size_t key_size, size_t value_size, hash_f hash, compare_f compare)
{
    return y_hashmap_init_capacity(map, key_size, value_size, HASHMAP_TABLE_SIZE, hash, compare);
}

int y_hashmap_put(y_hashmap *map, void *key, void *value)
{
    // 检查参数
    if (y_hashmap_valid(map) == YHASHMAP_INVALID)
        return YHASHMAP_ERROR;
    if (key == NULL || value == NULL)
        return YHASHMAP_ERROR;

    // 2. 计算hash
    size_t index = map->hash(key, map->key_element_size) % map->capacity;
    // 3. 查找key
    entry *current = map->bucket[index];

    // 4. 存在:
    // 更新value
    while (current)
    {
        if (map->compare(current->key, key) == 0)
        {
            memcpy(current->value, value, map->value_element_size);
            map->mod_count++;
            return YHASHMAP_OK;
        }
        current = current->next;
    }

    // 5. 不存在:
    // 判断是否扩容
    if (map->size == SIZE_MAX)
        return YHASHMAP_ERROR;
    if ((map->size + 1) > map->capacity * LOAD_FACTOR)
    {
        if (!y_hashmap_resize(map))
            return YHASHMAP_ERROR;
    }
    // 扩容之后重新计算 index
    index = map->hash(key, map->key_element_size) % map->capacity;
    // 创建entry
    entry *new_entry = malloc(sizeof(entry));
    if (new_entry == NULL)
        return YHASHMAP_ERROR;
    // 分配key空间
    new_entry->key = malloc(map->key_element_size);

    if (new_entry->key == NULL)
    {
        free(new_entry);
        return YHASHMAP_ERROR;
    }

    // 分配value空间
    new_entry->value = malloc(map->value_element_size);

    if (new_entry->value == NULL)
    {
        free(new_entry->key);
        free(new_entry);
        return YHASHMAP_ERROR;
    }
    // 复制key/value
    memcpy(new_entry->key,
           key,
           map->key_element_size);

    memcpy(new_entry->value,
           value,
           map->value_element_size);

    // 插入链表
    new_entry->next = map->bucket[index];
    map->bucket[index] = new_entry;
    map->size++;
    map->mod_count++;
    return YHASHMAP_OK;
}

void *y_hashmap_get(y_hashmap *map, const void *key)
{
    if (y_hashmap_valid(map) == YHASHMAP_INVALID || key == NULL)
        return NULL;
    if (map->capacity == 0)
        return NULL;
    size_t index = map->hash(key, map->key_element_size) % map->capacity;
    entry *current = map->bucket[index];
    while (current)
    {
        if (map->compare(current->key, key) == 0)
        {
            return current->value;
        }

        current = current->next;
    }
    return NULL;
}

size_t y_hashmap_getsize(y_hashmap *map)
{
    return map ? map->size : 0;
}

int y_hashmap_remove(y_hashmap *map, const void *key)
{
    if (y_hashmap_valid(map) == YHASHMAP_INVALID || key == NULL)
        return YHASHMAP_ERROR;
    if (map->capacity == 0)
        return YHASHMAP_ERROR;

    size_t index = map->hash(key, map->key_element_size) % map->capacity;
    entry *cur_node = map->bucket[index];
    entry *prev = NULL;
    while (cur_node)
    {
        entry *next = cur_node->next;
        if (map->compare(key, cur_node->key) == 0)
        {
            if (prev == NULL)
                map->bucket[index] = cur_node->next;
            else
                prev->next = cur_node->next;
            free(cur_node->key);
            free(cur_node->value);
            free(cur_node);

            map->size--;
            map->mod_count++;

            return YHASHMAP_OK;
        }
        prev = cur_node;
        cur_node = next;
    }
    return YHASHMAP_ERROR;
}

int y_hashmap_contains_key(y_hashmap *map, void *key)
{
    if (y_hashmap_valid(map) == YHASHMAP_INVALID || key == NULL)
        return YHASHMAP_ERROR;
    if (map->capacity == 0)
        return YHASHMAP_ERROR;
    size_t index = map->hash(key, map->key_element_size) % map->capacity;
    entry *current = map->bucket[index];
    while (current)
    {
        if (map->compare(current->key, key) == 0)
            return CONTAINS_KEY;
        current = current->next;
    }
    return NOTCONTAINS_KEY;
}

int y_hashmap_clear(y_hashmap *map)
{
    if (y_hashmap_valid(map) == YHASHMAP_INVALID)
        return YHASHMAP_ERROR;
    for (size_t i = 0; i < map->capacity; i++)
    {
        entry *current = map->bucket[i];

        while (current != NULL)
        {
            entry *next = current->next;

            free(current->key);
            free(current->value);
            free(current);

            current = next;
        }

        map->bucket[i] = NULL;
    }

    map->size = 0;
    map->mod_count++;

    return YHASHMAP_OK;
}

void y_free_hashmap(y_hashmap *map)
{
    if (map == NULL)
        return;
    for (size_t i = 0; i < map->capacity; ++i)
    {
        entry *cur_node = map->bucket[i];
        while (cur_node)
        {
            entry *next = cur_node->next;
            free(cur_node->key);
            free(cur_node->value);
            free(cur_node);
            cur_node = next;
        }
    }
    free(map->bucket);
    map->bucket = NULL;
    map->capacity = 0;
    map->size = 0;
    map->key_element_size = 0;
    map->value_element_size = 0;
    map->hash = NULL;
    map->compare = NULL;
    map->mod_count = 0;
}