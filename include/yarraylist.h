#ifndef YARRAYLIST_H
#define YARRAYLIST_H

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define YARRAYLIST_OK 1
#define YARRAYLIST_ERROR -1
#define YARRAYLIST_CONTAINS 1
#define YARRAYLIST_NOTCONTAINS 0
#define YARRAYLIST_VALID 1
#define YARRAYLIST_INVALID 0
#define YARRAYLIST_ISTEMPTY 1
#define YARRAYLIST_ISNOTEMPTY 0
#define YARRAYLIST_DEFAULT_CAPACITY 10

// // 使用
// y_arraylist list;
// y_arraylist_init(&list, sizeof(Item));

// 元素按字节浅拷贝；含指针的结构体由调用者管理指针所有权。
typedef struct y_arraylist
{
    void *data;          // 实际数据区域
    size_t capacity;     // 容量
    size_t size;         // 元素数量
    size_t element_size; // 单个元素大小
    size_t mod_count;    // 修改次数
} y_arraylist;

// 初始化函数要求 list 尚未初始化；再次初始化前先调用 y_arraylist_free。
int y_arraylist_init_capacity(y_arraylist *list, size_t element_size, size_t capacity);
int y_arraylist_init(y_arraylist *list, size_t element_size);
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
