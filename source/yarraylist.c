#include "yarraylist.h"

static inline int y_arraylist_valid(const y_arraylist *list)
{
    if (list == NULL)
        return YARRAYLIST_INVALID;

    if (list->size > list->capacity)
        return YARRAYLIST_INVALID;

    if (list->element_size == 0)
        return YARRAYLIST_INVALID;

    if (list->capacity > 0 && list->data == NULL)
        return YARRAYLIST_INVALID;

    if (list->capacity == 0 && list->data != NULL)
        return YARRAYLIST_INVALID;

    return YARRAYLIST_VALID;
}

static inline int y_arraylist_ptr_inside(
    const y_arraylist *list,
    const void *ptr)
{
    if (list->data == NULL || list->capacity == 0 || ptr == NULL)
        return 0;

    uintptr_t begin = (uintptr_t)list->data;
    uintptr_t end =
        begin + list->capacity * list->element_size;
    uintptr_t p = (uintptr_t)ptr;

    return p >= begin && p < end;
}

static inline int y_arraylist_resize(y_arraylist *list)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;

    size_t new_capacity;
    if (list->capacity == 0)
    {
        new_capacity = YARRAYLIST_DEFAULT_CAPACITY;
    }
    else
    {
        // capacity * 2
        if (list->capacity > SIZE_MAX / 2)
            return YARRAYLIST_ERROR;

        new_capacity = list->capacity << 1;
    }
    if (new_capacity > SIZE_MAX / list->element_size)
        return YARRAYLIST_ERROR;

    void *new_data = realloc(list->data, new_capacity * list->element_size);

    if (new_data == NULL)
        return YARRAYLIST_ERROR;

    list->data = new_data;
    list->capacity = new_capacity;

    return YARRAYLIST_OK;
}

static inline void *y_arraylist_ptr(const y_arraylist *list, size_t index)
{
    return (char *)list->data + index * list->element_size;
}

int y_arraylist_init_capacity(
    y_arraylist *list,
    size_t element_size,
    size_t capacity)
{
    if (list == NULL || element_size == 0)
        return YARRAYLIST_ERROR;

    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
    list->element_size = element_size;
    list->mod_count = 0;
    list->element_destroy_func = NULL;
    list->element_copy_func = NULL;

    if (capacity != 0 &&
        element_size > SIZE_MAX / capacity)
        return YARRAYLIST_ERROR;

    if (capacity != 0)
    {
        list->data = malloc(capacity * element_size);

        if (list->data == NULL)
        {
            list->element_size = 0;
            return YARRAYLIST_ERROR;
        }

        list->capacity = capacity;
    }

    return YARRAYLIST_OK;
}

int y_arraylist_init(y_arraylist *list, size_t element_size)
{
    return y_arraylist_init_capacity(list, element_size, YARRAYLIST_DEFAULT_CAPACITY);
}

int y_arraylist_set_destroy(y_arraylist *list, element_destroy_func func)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;
    list->element_destroy_func = func;
    return YARRAYLIST_OK;
}

int y_arraylist_set_copy(y_arraylist *list, element_copy_func func)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;
    list->element_copy_func = func;
    return YARRAYLIST_OK;
}

y_arraylist *y_arraylist_clone(const y_arraylist *src)
{
    if (y_arraylist_valid(src) == YARRAYLIST_INVALID)
        return NULL;
    y_arraylist *clone_res = malloc(sizeof(y_arraylist));
    if (clone_res == NULL)
        return NULL;
    if (y_arraylist_init_capacity(clone_res, src->element_size, src->capacity) != YARRAYLIST_OK)
    {
        free(clone_res);
        return NULL;
    }
    clone_res->element_destroy_func = src->element_destroy_func;
    clone_res->element_copy_func = src->element_copy_func;
    clone_res->size = src->size;
    if (clone_res->size > 0)
    {
        if (clone_res->element_copy_func)
        {
            for(size_t i = 0; i < clone_res->size; ++i) {
                void* d = y_arraylist_ptr(clone_res, i);
                void* s = y_arraylist_ptr(src, i);
                clone_res->element_copy_func(d, s);
            }
        }
        else
        {
            memcpy(clone_res->data, src->data, clone_res->size * clone_res->element_size);
        }
    }
    return clone_res;
}

int y_arraylist_trim_to_size(y_arraylist *list)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;

    if (list->size == 0)
    {
        free(list->data);
        list->data = NULL;
        list->capacity = 0;
        list->mod_count++;
        return YARRAYLIST_OK;
    }

    if (list->capacity <= list->size)
        return YARRAYLIST_OK;

    if (list->size > SIZE_MAX / list->element_size)
        return YARRAYLIST_ERROR;

    void *new_data = realloc(list->data, list->size * list->element_size);
    if (new_data == NULL)
        return YARRAYLIST_ERROR;

    list->data = new_data;
    list->capacity = list->size;
    list->mod_count++;

    return YARRAYLIST_OK;
}

int y_arraylist_add(y_arraylist *list, const void *item)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID || item == NULL)
        return YARRAYLIST_ERROR;
    void *dest;

    if (list->size >= list->capacity)
    {
        // 需要扩容，item 可能指向内部，先保存副本。主要防止自引用问题
        void *temp = malloc(list->element_size);
        if (temp == NULL)
            return YARRAYLIST_ERROR;

        memcpy(temp, item, list->element_size);
        int rc = y_arraylist_resize(list);
        if (rc != YARRAYLIST_OK)
        {
            free(temp);
            return YARRAYLIST_ERROR;
        }
        dest = y_arraylist_ptr(list, list->size);
        if (list->element_copy_func)
            list->element_copy_func(dest, temp);
        else
            memcpy(dest, temp, list->element_size);
        free(temp);
    }
    else
    {
        // 不扩容，目标与源地址不重叠，直接复制
        dest = y_arraylist_ptr(list, list->size);
        if (list->element_copy_func)
            list->element_copy_func(dest, item);
        else
            memcpy(dest, item, list->element_size);
    }

    list->size++;
    list->mod_count++;
    return YARRAYLIST_OK;
}

int y_arraylist_insert(y_arraylist *list, size_t index, const void *item)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;
    if (item == NULL || index > list->size)
        return YARRAYLIST_ERROR;
    // temp：提前把item存入temp，用于防止item是通过y_arraylist_get获取的元素时，导致原地址上的元素发生改变的问题。
    void *temp = malloc(list->element_size);

    if (temp == NULL)
        return YARRAYLIST_ERROR;

    memcpy(temp, item, list->element_size);

    if (list->size >= list->capacity)
    {
        if (y_arraylist_resize(list) != YARRAYLIST_OK)
        {
            free(temp);
            return YARRAYLIST_ERROR;
        }
    }

    void *dest = y_arraylist_ptr(list, index);

    memmove((char *)dest + list->element_size, dest,
            (list->size - index) * list->element_size);

    if (list->element_copy_func)
        list->element_copy_func(dest, temp);
    else
        memcpy(dest, temp, list->element_size);

    free(temp);

    list->size++;
    list->mod_count++;

    return YARRAYLIST_OK;
}

int y_arraylist_set(y_arraylist *list, size_t index, const void *item)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;

    if (item == NULL || index >= list->size)
        return YARRAYLIST_ERROR;

    void *dest = y_arraylist_ptr(list, index);

    // 自己赋值给自己，什么都不用做
    if (item == dest)
        return YARRAYLIST_OK;

    void *temp = malloc(list->element_size);

    if (temp == NULL)
        return YARRAYLIST_ERROR;

    memcpy(temp, item, list->element_size);

    if (list->element_destroy_func)
    {
        list->element_destroy_func(dest);
    }

    if (list->element_copy_func)
        list->element_copy_func(dest, temp);
    else
        memcpy(dest, temp, list->element_size);

    free(temp);

    list->mod_count++;

    return YARRAYLIST_OK;
}

int y_arraylist_remove(y_arraylist *list, size_t index)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;
    if (index >= list->size)
        return YARRAYLIST_ERROR;

    void *dest = y_arraylist_ptr(list, index);
    if (list->element_destroy_func)
    {
        list->element_destroy_func(dest);
    }
    memmove(dest,
            (char *)dest + list->element_size,
            (list->size - index - 1) * list->element_size);
    list->size--;
    list->mod_count++;
    return YARRAYLIST_OK;
}

int y_arraylist_detach(y_arraylist *list, size_t index, void *out)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;

    if (index >= list->size)
        return YARRAYLIST_ERROR;

    if (out == NULL)
        return YARRAYLIST_ERROR;

    // out 不能指向 ArrayList 内部
    if (y_arraylist_ptr_inside(list, out))
        return YARRAYLIST_ERROR;

    void *dest = y_arraylist_ptr(list, index);

    /*
        复制元素给调用者
        注意：
        这里不会调用 destroy
        所有权转移给 out
    */
    memcpy(out, dest, list->element_size);

    /*
        移动后面的元素覆盖当前位置
    */
    memmove(dest,
            (char *)dest + list->element_size,
            (list->size - index - 1) * list->element_size);

    list->size--;
    list->mod_count++;

    return YARRAYLIST_OK;
}

void *y_arraylist_get(const y_arraylist *list, size_t index)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return NULL;
    if (index >= list->size)
        return NULL;
    return y_arraylist_ptr(list, index);
}

void *y_arraylist_front(const y_arraylist *list)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return NULL;
    if (list->size == 0)
        return NULL;
    return y_arraylist_get(list, 0);
}

void *y_arraylist_back(const y_arraylist *list)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return NULL;
    if (list->size == 0)
        return NULL;
    return y_arraylist_get(list, list->size - 1);
}

int y_arraylist_contains(const y_arraylist *list, const void *item, int (*match)(const void *a, const void *b))
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;
    if (item == NULL || match == NULL)
        return YARRAYLIST_ERROR;
    size_t length = y_arraylist_size(list);
    for (size_t i = 0; i < length; i++)
    {
        void *cur_item = y_arraylist_get(list, i);
        if (match(cur_item, item) == 0)
            return YARRAYLIST_CONTAINS;
    }
    return YARRAYLIST_NOTCONTAINS;
}

void y_arraylist_clear(y_arraylist *list)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return;

    if (list->element_destroy_func)
    {
        for (size_t i = 0; i < list->size; i++)
        {
            list->element_destroy_func(
                y_arraylist_ptr(list, i));
        }
    }

    list->size = 0;
    list->mod_count++;
}

size_t y_arraylist_size(const y_arraylist *list) { return list ? list->size : 0; }

int y_arraylist_is_empty(const y_arraylist *list)
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return YARRAYLIST_ERROR;
    return list->size == 0 ? YARRAYLIST_ISTEMPTY : YARRAYLIST_ISNOTEMPTY;
}

void y_arraylist_sort(y_arraylist *list, int (*cmp)(const void *, const void *))
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return;
    if (cmp == NULL || list->size <= 1)
        return;

    qsort(list->data, list->size, list->element_size, cmp);
    list->mod_count++;
}

void y_arraylist_sort_particular(y_arraylist *list, size_t start_index, size_t end_index, int (*cmp)(const void *a, const void *b))
{
    if (y_arraylist_valid(list) == YARRAYLIST_INVALID)
        return;
    if (cmp == NULL || list->size <= 1)
        return;

    if (start_index > end_index ||
        end_index >= list->size ||
        start_index >= list->size)
        return;

    qsort(
        y_arraylist_ptr(list, start_index),
        end_index - start_index + 1,
        list->element_size,
        cmp);

    list->mod_count++;
}

void y_arraylist_free(y_arraylist *list)
{
    if (list == NULL)
        return;
    if (list->element_destroy_func)
    {
        for (size_t i = 0; i < list->size; i++)
        {
            list->element_destroy_func(
                y_arraylist_ptr(list, i));
        }
    }
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
    list->element_size = 0;
    list->mod_count = 0;
    list->element_destroy_func = NULL;
    list->element_copy_func = NULL;
}