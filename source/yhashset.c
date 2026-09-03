#include"yhashset.h"

static inline int y_hashset_valid(const y_hashset *set)
{
    if (set == NULL)
        return 0;

    if (set->size > set->capacity)
        return 0;

    if (set->key_element_size == 0 || set->value_element_size == 0)
        return 0;
    if (set->capacity > 0 && set->bucket == NULL)
        return 0;

    if (set->capacity == 0 && set->bucket != NULL)
        return 0;

    return 1;
}

typedef struct
{
    size_t bucket_index;
    entry **current_link;
    entry **last_link;

    entry *last_returned;

    size_t expected_mod_count;
} y_hashset_iterator_state;

static int y_hashset_iterator_has_next(y_iterator *it)
{
    if (it == NULL ||
        it->container == NULL ||
        it->state == NULL)
    {
        return YITERATOR_ERROR;
    }
    y_hashset *set = it->container;
    y_hashset_iterator_state *state = it->state;
    if (set->mod_count != state->expected_mod_count)
        return YITERATOR_MODIFIED;

    return state->current_link != NULL && *state->current_link != NULL;
}

static void *y_hashset_iterator_next(y_iterator *it)
{
    if (it == NULL ||
        it->container == NULL ||
        it->state == NULL)
    {
        return NULL;
    }
    y_hashset *set = it->container;
    y_hashset_iterator_state *state = it->state;
    if (state->expected_mod_count != set->mod_count)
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
    while (state->bucket_index < set->capacity)
    {
        if (set->bucket[state->bucket_index] != NULL)
        {
            state->current_link = &set->bucket[state->bucket_index];
            break;
        }
        state->bucket_index++;
    }
    return result->key;
}

static int y_hashset_iterator_remove(y_iterator *it)
{
    if (it == NULL ||
        it->container == NULL ||
        it->state == NULL)
    {
        return YITERATOR_ERROR;
    }
    y_hashset *set = it->container;
    y_hashset_iterator_state *state = it->state;

    if (state->expected_mod_count != set->mod_count)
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

    set->size--;
    set->mod_count++;

    state->expected_mod_count = set->mod_count;

    state->last_returned = NULL;
    state->last_link = NULL;

    return YITERATOR_OK;
}

static void y_hashset_iterator_destroy(y_iterator *it)
{
    if (it == NULL)
        return;

    free(it->state);
    free(it);
}

y_iterator *hashset_iterator(y_hashset *set)
{
    if (!y_hashset_valid(set))
        return NULL;
    y_iterator *it = malloc(sizeof(y_iterator));
    if (it == NULL)
        return NULL;
    y_hashset_iterator_state *state = malloc(sizeof(y_hashset_iterator_state));
    if (state == NULL)
    {
        free(it);
        return NULL;
    }
    *state = (y_hashset_iterator_state){
        .bucket_index = 0,
        .current_link = NULL,
        .last_link = NULL,
        .last_returned = NULL,
        .expected_mod_count = set->mod_count};

    while (state->bucket_index < set->capacity)
    {
        if (set->bucket[state->bucket_index] != NULL)
        {
            state->current_link = &(set->bucket[state->bucket_index]);
            break;
        }
        state->bucket_index++;
    }
    it->container = set;
    it->state = state;

    it->has_next = y_hashset_iterator_has_next;
    it->next = y_hashset_iterator_next;
    it->remove = y_hashset_iterator_remove;
    it->destroy = y_hashset_iterator_destroy;

    return it;
}
