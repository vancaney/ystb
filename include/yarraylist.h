#ifndef YARRAYLIST_H
#define YARRAYLIST_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define YARRAYLIST_OK 1
#define YARRAYLIST_ERROR -1
#define YARRAYLIST_CONTAINS 1
#define YARRAYLIST_NOTCONTAINS 0
#define YARRAYLIST_VALID 1
#define YARRAYLIST_INVALID 0
#define YARRAYLIST_ISTEMPTY 1
#define YARRAYLIST_ISNOTEMPTY 0
#define YARRAYLIST_DEFAULT_CAPACITY 10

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

// // 使用
// y_arraylist list;
// y_arraylist_init(&list, sizeof(Item));
// y_arraylist_set_destroy(&list, item_destroy);
// y_arraylist_set_copy(&list, item_copy);

// Item local = { .name = "hello", .values = (int[]){1,2,3}, .value_count = 3 };
// y_arraylist_add(&list, &local);
// // local 和 list 内部的副本互不影响，local 之后想怎么用/怎么free都行
typedef void (*element_destroy_func)(void *element);           // 释放元素中的指针成员，默认为NULL
typedef void (*element_copy_func)(void *dst, const void *src); // 深拷贝元素中的指针成员，默认为NULL

typedef struct y_arraylist
{
    void *data;          // 实际数据区域
    size_t capacity;     // 容量
    size_t size;         // 元素数量
    size_t element_size; // 单个元素大小
    size_t mod_count;    // 修改次数
    element_destroy_func element_destroy_func;
    element_copy_func element_copy_func;
} y_arraylist;

int y_arraylist_init_capacity(y_arraylist *list, size_t element_size, size_t capacity);
int y_arraylist_init(y_arraylist *list, size_t element_size);
int y_arraylist_set_destroy(y_arraylist *list, element_destroy_func func);
int y_arraylist_set_copy(y_arraylist *list, element_copy_func func);
y_arraylist *y_arraylist_clone(const y_arraylist *src);

int y_arraylist_trim_to_size(y_arraylist *list);

int y_arraylist_add(y_arraylist *list, const void *item);
// 指定位置插入，后面元素全部向后移动一格
int y_arraylist_insert(y_arraylist *list, size_t index, const void *item);
// 修改指定位置元素，不会改变容器中元素的位置
int y_arraylist_set(y_arraylist *list, size_t index, const void *item);

int y_arraylist_remove(y_arraylist *list, size_t index);
int y_arraylist_detach(y_arraylist *list, size_t index, void *out);

void *y_arraylist_get(const y_arraylist *list, size_t index);

void *y_arraylist_front(const y_arraylist *list);
void *y_arraylist_back(const y_arraylist *list);
int y_arraylist_contains(const y_arraylist *list, const void *item, int (*match)(const void *a, const void *b));
size_t y_arraylist_size(const y_arraylist *list);
int y_arraylist_is_empty(const y_arraylist *list);

void y_arraylist_clear(y_arraylist *list);

void y_arraylist_sort(y_arraylist *list, int (*cmp)(const void *, const void *));
void y_arraylist_sort_particular(y_arraylist *list, size_t start_index, size_t end_index, int (*cmp)(const void *a, const void *b));
void y_arraylist_free(y_arraylist *list);

#endif