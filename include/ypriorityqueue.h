#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

#include "yheap.h"

// PriorityQueue 本质上就是 y_heap。
typedef y_heap y_priority_queue;

static inline int y_priority_queue_init(
    y_priority_queue *queue,
    size_t element_size,
    compare_func cmp)
{
    return y_heap_init(queue, element_size, cmp);
}

static inline size_t y_priority_queue_size(y_priority_queue *queue)
{
    return heap_size(queue);
}

static inline int y_priority_queue_is_empty(y_priority_queue *queue)
{
    return y_heap_is_empty(queue);
}

static inline int y_priority_queue_offer(
    y_priority_queue *queue,
    const void *item)
{
    return y_heap_offer(queue, item);
}

// out 必须指向至少 element_size 字节的可写内存。
static inline int y_priority_queue_poll(
    y_priority_queue *queue,
    void *out)
{
    return y_heap_poll(queue, out);
}

static inline int y_priority_queue_peek(
    y_priority_queue *queue,
    void *out)
{
    return y_heap_peek(queue, out);
}

static inline int y_priority_queue_remove(
    y_priority_queue *queue,
    const void *item,
    int (*equals_func)(const void *, const void *))
{
    return y_heap_remove(queue, (void *)item, equals_func);
}

// 释放队列存储空间；元素内部指针由调用方管理。
static inline void y_priority_queue_free(y_priority_queue *queue)
{
    y_free_heap(queue);
}

#endif
