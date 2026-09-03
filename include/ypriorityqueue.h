#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H
#include "yheap.h"
/* * PriorityQueue 本质上就是 y_heap。 */
typedef y_heap y_priority_queue;
/* * ============================================================
 * 初始化
 * ============================================================
 * * PriorityQueue 需要知道：
 * * 1. 每个元素的大小
 * 2. 比较函数 * * compare 决定优先级： *
 * compare(a, b) < 0 * * 表示 a 的优先级高于 b。
 */
static inline int y_priority_queue_init(y_priority_queue *queue, size_t element_size, compare_func cmp) { return y_heap_init(queue, element_size, cmp); }
/* * ============================================================
 * 设置深拷贝函数
 * ============================================================
 */
static inline int y_priority_queue_set_copy(y_priority_queue *queue, element_copy_func func) { return y_heap_set_copy(queue, func); }
/* * ============================================================
 * 设置元素销毁函数
 * ============================================================
 */
static inline int y_priority_queue_set_destroy(y_priority_queue *queue, element_destroy_func func) { return y_heap_set_destroy(queue, func); }
/* * ============================================================
 * size
 * ============================================================
 */
static inline size_t y_priority_queue_size(y_priority_queue *queue) { return heap_size(queue); }
/* * ============================================================
 * is_empty
 * ============================================================
 */
static inline int y_priority_queue_is_empty(y_priority_queue *queue) { return y_heap_is_empty(queue); }
/*
 * ============================================================
 * offer
 * ============================================================
 *
 * 向优先队列加入元素。
 */
static inline int y_priority_queue_offer(y_priority_queue *queue, const void *item) { return y_heap_offer(queue, item); }
/* * ============================================================
 * poll
 * ============================================================
 *
 * 删除并获取优先级最高的元素。
 * * out 必须指向一块至少 element_size 大小的内存。
 * * 例如：
 * * int value; * y_priority_queue_poll(&queue, &value);
 */
static inline int y_priority_queue_poll(y_priority_queue *queue, void *out) { return y_heap_poll(queue, out); }
/* * ============================================================
 * peek
 * ============================================================
 *
 * 获取堆顶元素，但不删除。
 */
static inline int y_priority_queue_peek(y_priority_queue *queue, void *out) { return y_heap_peek(queue, out); }
/* * ============================================================ * remove * ============================================================ * * 删除第一个匹配的元素。 */ static inline int y_priority_queue_remove(y_priority_queue *queue, const void *item, int (*equals_func)(const void *, const void *)) { return y_heap_remove(queue, (void *)item, equals_func); } /* * ============================================================ * free * ============================================================ * * 不再传 free_func。 * * 因为： * * y_priority_queue_set_destroy() * * 已经把元素销毁函数保存到了 heap 内部。 */
static inline void y_priority_queue_free(y_priority_queue *queue) { y_free_heap(queue); }
#endif
