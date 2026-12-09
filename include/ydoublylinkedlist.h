#ifndef YDOUBLY_LIST_H
#define YDOUBLY_LIST_H
#include "ynode.h"

#define YDOUBLELINKEDLIST_OK 1
#define YDOUBLELINKEDLIST_ERROR -1
#define YDOUBLELINKEDLIST_VALID 1
#define YDOUBLELINKEDLIST_INVALID 0
typedef struct y_doubly_linked_list
{
    y_node *head;
    y_node *tail;
    size_t size;
    size_t node_size;
} y_doubly_linked_list;

// 元素按字节浅拷贝；含指针的元素由调用方管理指针所有权和生命周期。
void y_dlist_init(y_doubly_linked_list *list, size_t node_size);

void y_dlist_insert_head(y_doubly_linked_list *list, void *data);
void y_dlist_insert_tail(y_doubly_linked_list *list, void *data);
void y_dlist_delete(y_doubly_linked_list *list, size_t index);
void y_dlist_free(y_doubly_linked_list *list);
size_t y_dlist_length(y_doubly_linked_list *list);
void y_dlist_sort(y_doubly_linked_list *list, int (*compare_fun)(const void *a, const void *b));
void y_dlist_sort_particular(y_doubly_linked_list *list, size_t start_index, size_t end_index, int (*compare_fun)(const void *a, const void *b));
void *y_dlist_get(y_doubly_linked_list *list, size_t index);
#endif
