#include "ydoublylinkedlist.h"

static inline int y_dlist_valid(const y_doubly_linked_list *list)
{
    if (list == NULL)
        return YDOUBLELINKEDLIST_INVALID;
    if (list->node_size == 0)
        return YDOUBLELINKEDLIST_INVALID;
    return YDOUBLELINKEDLIST_VALID;
}

void y_dlist_init(y_doubly_linked_list *list, size_t node_size)
{
    if (list == NULL || node_size == 0)
        return;
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    list->node_size = node_size;
    list->df = NULL;
    list->cf = NULL;
}

int y_dlist_set_destroy(y_doubly_linked_list *list, element_destroy_f func)
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return YDOUBLELINKEDLIST_ERROR;
    list->df = func;
    return YDOUBLELINKEDLIST_OK;
}

int y_dlist_set_copy(y_doubly_linked_list *list, element_copy_f func)
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return YDOUBLELINKEDLIST_ERROR;
    list->cf = func;
    return YDOUBLELINKEDLIST_OK;
}

void y_dlist_insert_head(y_doubly_linked_list *list, void *data)
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return;
    y_node *new_node = create_node(list->node_size);
    if (!new_node)
        return;
    if (list->cf)
        list->cf(new_node->data, data);
    else
        memcpy(new_node->data, data, list->node_size);
    new_node->next = list->head;
    new_node->prev = NULL;
    if (list->head)
        list->head->prev = new_node;
    else
        list->tail = new_node;
    list->head = new_node;
    list->size++;
}

void y_dlist_insert_tail(y_doubly_linked_list *list, void *data)
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return;
    y_node *new_node = create_node(list->node_size);
    if (!new_node)
        return;
    if (list->cf)
        list->cf(new_node->data, data);
    else
        memcpy(new_node->data, data, list->node_size);
    new_node->next = NULL;
    new_node->prev = list->tail;
    if (list->tail)
        list->tail->next = new_node;
    else
        list->head = new_node;
    list->tail = new_node;
    list->size++;
}

void y_dlist_delete(y_doubly_linked_list *list, size_t index)
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return;

    if (index >= list->size)
        return;

    y_node *temp;

    // 删除头
    if (index == 0)
    {
        temp = list->head;

        list->head = temp->next;

        if (list->head)
            list->head->prev = NULL;
        else
            list->tail = NULL;
    }

    // 删除尾
    else if (index == list->size - 1)
    {
        temp = list->tail;

        list->tail = temp->prev;
        list->tail->next = NULL;
    }

    // 删除中间
    else
    {
        if (index < list->size / 2)
        {
            temp = list->head;
            for (size_t i = 0; i < index; i++)
                temp = temp->next;
        }
        else
        {
            temp = list->tail;
            for (size_t i = list->size - 1; i > index; i--)
                temp = temp->prev;
        }
        temp->prev->next = temp->next;
        temp->next->prev = temp->prev;
    }

    if (list->df)
    {
        list->df(temp->data);
    }
    free(temp->data);
    free(temp);
    list->size--;
}

void y_dlist_free(y_doubly_linked_list *list)
{
    if (list == NULL)
        return;
    y_node *temp = list->head;
    while (temp)
    {
        y_node *next = temp->next;
        if (list->df)
        {
            list->df(temp->data);
        }
        free(temp->data);
        free(temp);
        temp = next;
    }
    list->head = list->tail = NULL;
    list->size = 0;
    list->df = NULL;
    list->cf = NULL;
}

// 获取链表长度
size_t y_dlist_length(y_doubly_linked_list *list)
{
    return list ? list->size : 0;
}

#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
/* BSD/macOS 风格: arg 在前 */
static int y_dlist_node_cmp(void *arg, const void *a, const void *b)
{
    y_node *na = *(y_node **)a;
    y_node *nb = *(y_node **)b;
    int (*compare_node)(const void *, const void *) = (int (*)(const void *, const void *))arg;
    return compare_node(na->data, nb->data);
}
#define Y_DL_QSORT_R(base, n, size, arg, cmp) \
    qsort_r((base), (n), (size), (arg), (cmp))
#else
/* glibc 风格: arg 在后 */
static int y_dlist_node_cmp(const void *a, const void *b, void *arg)
{
    y_node *na = *(y_node **)a;
    y_node *nb = *(y_node **)b;
    int (*compare_node)(const void *, const void *) = (int (*)(const void *, const void *))arg;
    return compare_node(na->data, nb->data);
}
#define Y_DL_QSORT_R(base, n, size, arg, cmp) \
    qsort_r((base), (n), (size), (cmp), (arg))
#endif

void y_dlist_sort(y_doubly_linked_list *list, int (*compare_fun)(const void *a, const void *b))
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return;
    if (compare_fun == NULL)
        return;
    size_t len = y_dlist_length(list);
    if (len <= 1)
        return;
    y_node **node_arr = malloc(sizeof(y_node *) * len);
    if (node_arr == NULL)
        return;
    size_t index = 0;
    y_node *a_cur = list->head;
    while (a_cur)
    {
        node_arr[index++] = a_cur;
        a_cur = a_cur->next;
    }

    Y_DL_QSORT_R(node_arr, len, sizeof(y_node *), compare_fun, y_dlist_node_cmp);
    for (size_t i = 0; i < len; ++i)
    {
        node_arr[i]->prev = (i == 0) ? NULL : node_arr[i - 1];
        node_arr[i]->next = (i == len - 1) ? NULL : node_arr[i + 1];
    }

    list->head = node_arr[0];
    list->tail = node_arr[len - 1];
    free(node_arr);
}

void y_dlist_sort_particular(y_doubly_linked_list *list, size_t start_index, size_t end_index, int (*compare_fun)(const void *a, const void *b))
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return;
    if (compare_fun == NULL)
        return;
    if (start_index > end_index ||
        end_index >= list->size ||
        start_index >= list->size)
        return;
    size_t len = end_index - start_index + 1;
    y_node **node_arr = malloc(sizeof(y_node *) * len);
    if (node_arr == NULL)
        return;
    size_t node_arr_index = 0;
    size_t cnt = 0;
    y_node *a_cur = list->head;
    y_node *before_node = NULL;
    y_node *after_node = NULL;
    while (a_cur)
    {
        if (cnt >= start_index && cnt <= end_index)
        {
            if (cnt == start_index)
                before_node = a_cur->prev;
            if (cnt == end_index)
                after_node = a_cur->next;
            node_arr[node_arr_index++] = a_cur;
        }
        a_cur = a_cur->next;
        cnt++;
    }
    Y_DL_QSORT_R(node_arr, len, sizeof(y_node *), compare_fun, y_dlist_node_cmp);
    for (size_t i = 0; i < len; ++i)
    {
        node_arr[i]->prev = (i == 0) ? before_node : node_arr[i - 1];
        node_arr[i]->next = (i == len - 1) ? after_node : node_arr[i + 1];
    }

    if (before_node)
    {
        before_node->next = node_arr[0];
    }
    else
    {
        list->head = node_arr[0];
    }
    if (after_node)
    {
        after_node->prev = node_arr[len - 1];
    }
    else
    {
        list->tail = node_arr[len - 1];
    }
    free(node_arr);
}

void *y_dlist_get(y_doubly_linked_list *list, size_t index)
{
    if (y_dlist_valid(list) == YDOUBLELINKEDLIST_INVALID)
        return NULL;
    if (index >= list->size)
        return NULL;
    size_t mid = list->size / 2;
    if (index < mid)
    {
        y_node *a_cur = list->head;
        size_t cnt = 0;
        while (a_cur)
        {
            if (cnt == index)
                return a_cur->data;
            a_cur = a_cur->next;
            cnt++;
        }
    }
    else
    {
        y_node *a_cur = list->tail;
        size_t cnt = list->size - 1;
        while (a_cur)
        {
            if (cnt == index)
                return a_cur->data;
            a_cur = a_cur->prev;
            cnt--;
        }
    }
    return NULL;
}