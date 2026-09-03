#ifndef YDOUBLY_LIST_H
#define YDOUBLY_LIST_H
#include "ynode.h"

#define YDOUBLELINKEDLIST_OK 1
#define YDOUBLELINKEDLIST_ERROR -1
#define YDOUBLELINKEDLIST_VALID 1
#define YDOUBLELINKEDLIST_INVALID 0
// typedef struct {
//     char *name;
//     int  *values;
//     int   value_count;
// } Item;

// void item_copy(void *dst_v, const void *src_v) {
//     Item *dst = (Item *)dst_v;
//     const Item *src = (const Item *)src_v;

//     dst->name = src->name ? strdup(src->name) : NULL;

//     if (src->values && src->value_count > 0) {
//         dst->values = malloc(sizeof(int) * src->value_count);
//         memcpy(dst->values, src->values, sizeof(int) * src->value_count);
//     } else {
//         dst->values = NULL;
//     }
// }

// void item_destroy(void *elem_v) {
//     Item *elem = (Item *)elem_v;
//     free(elem->name);
//     free(elem->values);
// }
typedef void (*element_destroy_f)(void *element);           // 释放元素中的指针成员，不要释放手动y_node.data！！！默认为NULL
typedef void (*element_copy_f)(void *dst, const void *src); // 深拷贝元素中的指针成员，默认为NULL

typedef struct y_doubly_linked_list
{
    y_node *head;
    y_node *tail;
    size_t size;
    size_t node_size;
    element_destroy_f df;
    element_copy_f cf;
} y_doubly_linked_list;

void y_dlist_init(y_doubly_linked_list *list, size_t node_size);
int y_dlist_set_destroy(y_doubly_linked_list *list, element_destroy_f func);
int y_dlist_set_copy(y_doubly_linked_list *list, element_copy_f func);

void y_dlist_insert_head(y_doubly_linked_list *list, void *data);
void y_dlist_insert_tail(y_doubly_linked_list *list, void *data);
void y_dlist_delete(y_doubly_linked_list *list, size_t index);
void y_dlist_free(y_doubly_linked_list *list);
size_t y_dlist_length(y_doubly_linked_list *list);
void y_dlist_sort(y_doubly_linked_list *list, int (*compare_fun)(const void *a, const void *b));
void y_dlist_sort_particular(y_doubly_linked_list *list, size_t start_index, size_t end_index, int (*compare_fun)(const void *a, const void *b));
void *y_dlist_get(y_doubly_linked_list *list, size_t index);
#endif