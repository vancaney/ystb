#ifndef YHEAP_H
#define YHEAP_H
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>

#define Y_HEAP_OK 1
#define Y_HEAP_ERR 0
#define Y_HEAP_DEFAULT_CAPACITY 10

/**
 * 比较函数指针类型。
 * @param a 指向第一个元素的数据指针
 * @param b 指向第二个元素的数据指针
 * @return
 *   -1  如果 a < b
 *    0  如果 a == b
 *    1  如果 a > b
 * 用于决定堆的优先级关系（小根堆/大根堆）。
 */
typedef int (*compare_func)(const void *, const void *);

typedef struct y_heap
{
    void *data;
    size_t size;
    size_t capacity;
    size_t element_size; // 单个元素大小
    size_t mod_count;    // 修改次数
    compare_func compare;
} y_heap;

// 元素按字节浅拷贝；含指针元素的生命周期由调用方管理。
// data数组通过懒加载在实际需要插入元素的时候再分配空间，初始化堆不会给data分配内存。
int y_heap_init(y_heap *heap, size_t element_size, compare_func cmp);
int y_heap__init_capacity(y_heap *heap, size_t element_size, compare_func cmp, size_t capacity);

size_t heap_size(y_heap *heap);

int y_heap_is_empty(y_heap *heap);

// 插入元素
int y_heap_offer(y_heap *heap, const void *item);

// 删除并返回堆顶元素
int y_heap_poll(y_heap *heap, void *out);

// 获取堆顶元素
int y_heap_peek(y_heap *heap, void* out);

// 从堆中移除第一个匹配的元素
int y_heap_remove(y_heap *heap, void *item, int (*equals_func)(const void *, const void *));

// 支持自定义释放函数，防止内存泄漏。
void y_free_heap(y_heap *heap);
#endif
