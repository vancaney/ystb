#include "yheap.h"
#include <stdint.h>
#include <string.h>

/*
 * ============================================================
 * 内部工具函数
 * ============================================================
 */

/*
 * 判断 heap 是否处于合法状态
 */
static inline int y_heap_valid(const y_heap *heap)
{
    if (heap == NULL)
        return 0;

    if (heap->size > heap->capacity)
        return 0;

    if (heap->element_size == 0)
        return 0;

    if (heap->compare == NULL)
        return 0;

    /*
     * capacity > 0 时必须有 data
     */
    if (heap->capacity > 0 && heap->data == NULL)
        return 0;

    /*
     * capacity == 0 时必须没有 data
     *
     * 你的 heap 使用懒加载，因此初始化之后：
     *
     * data     = NULL
     * capacity = 0
     */
    if (heap->capacity == 0 && heap->data != NULL)
        return 0;

    return 1;
}

/*
 * 返回指定 index 对应元素的地址
 */
static inline void *y_heap_ptr(const y_heap *heap, size_t index)
{
    return (char *)heap->data + index * heap->element_size;
}

/*
 * 交换两个元素
 *
 * 注意：
 * heap->data 是连续内存，因此不能：
 *
 *     y_swap(&heap->data[index], ...)
 *
 * 因为 data 不是 void* 数组。
 *
 * 必须交换 element_size 个字节。
 */
static void y_heap_swap(y_heap *heap, size_t a, size_t b)
{
    if (a == b)
        return;

    void *pa = y_heap_ptr(heap, a);
    void *pb = y_heap_ptr(heap, b);

    void *temp = malloc(heap->element_size);

    if (temp == NULL)
        return;

    memcpy(temp, pa, heap->element_size);
    memcpy(pa, pb, heap->element_size);
    memcpy(pb, temp, heap->element_size);

    free(temp);
}

/*
 * ============================================================
 * 扩容
 * ============================================================
 */

static int y_heap_resize(y_heap *heap)
{
    if (!y_heap_valid(heap))
        return Y_HEAP_ERR;

    size_t new_capacity;

    /*
     * 第一次插入：
     *
     * capacity = 0
     * data     = NULL
     *
     * 懒加载到默认容量
     */
    if (heap->capacity == 0)
    {
        new_capacity = Y_HEAP_DEFAULT_CAPACITY;
    }
    else
    {
        /*
         * 和你的 ArrayList 一样，增长 50%
         */
        size_t growth = heap->capacity / 2;

        if (growth == 0)
            growth = 1;

        if (heap->capacity > SIZE_MAX - growth)
            return Y_HEAP_ERR;

        new_capacity = heap->capacity + growth;
    }

    /*
     * 防止：
     *
     * new_capacity * element_size
     *
     * 溢出
     */
    if (new_capacity > SIZE_MAX / heap->element_size)
        return Y_HEAP_ERR;

    void *new_data = realloc(
        heap->data,
        new_capacity * heap->element_size);

    if (new_data == NULL)
        return Y_HEAP_ERR;

    heap->data = new_data;
    heap->capacity = new_capacity;

    return Y_HEAP_OK;
}

/*
 * ============================================================
 * Heapify Up
 * ============================================================
 *
 * 新元素永远先放到最后：
 *
 *             0
 *           /   \
 *          1     2
 *        /  \
 *       3    4
 *
 * 新元素假设放在 4
 *
 * 然后：
 *
 * parent = (index - 1) / 2
 *
 * 如果 child 比 parent 更有优先级，就交换。
 */
// 递归可能导致栈溢出，改为迭代方式
//  void y_heapify_up(y_heap* heap, int index)
//  {
//      int parent_index = (index - 1) / 2;
//      if( index > 0 && heap->compare(heap->data[index], heap->data[parent_index]) < 0)
//      {
//          // Swap the current node with its parent
//          y_swap(&heap->data[index], &heap->data[parent_index]);
//         // Recursively heapify up
//         y_heapify_up(heap, parent_index);
//     }
static void y_heapify_up(y_heap *heap, size_t index)
{
    while (index > 0)
    {
        size_t parent_index = (index - 1) / 2;

        void *current = y_heap_ptr(heap, index);
        void *parent = y_heap_ptr(heap, parent_index);

        /*
         * compare < 0：
         *
         * current < parent
         *
         * 对于普通整数 compare：
         *
         *     1 < 5
         *
         * 因此 1 应该在上面。
         *
         * => 小根堆
         *
         * 如果用户把 compare 反过来，
         * 就可以实现大根堆。
         */
        if (heap->compare(current, parent) < 0)
        {
            y_heap_swap(heap, index, parent_index);
            index = parent_index;
        }
        else
        {
            break;
        }
    }
}

/*
 * ============================================================
 * Heapify Down
 * ============================================================
 *
 * poll 删除堆顶以后：
 *
 * 1. 把最后一个元素放到 root
 * 2. root 可能破坏堆性质
 * 3. 向下寻找更优先的 child
 */
static void y_heapify_down(y_heap *heap, size_t index)
{
    while (1)
    {
        size_t best = index;

        size_t left = index * 2 + 1;
        size_t right = index * 2 + 2;

        /*
         * 左孩子是否比当前节点更优先
         */
        if (left < heap->size)
        {
            void *left_ptr = y_heap_ptr(heap, left);
            void *best_ptr = y_heap_ptr(heap, best);

            if (heap->compare(left_ptr, best_ptr) < 0)
                best = left;
        }

        /*
         * 右孩子是否比目前找到的 best 更优先
         *
         * 这里很重要：
         *
         * 不是拿 right 和 index 比，
         * 而是拿 right 和 best 比。
         *
         * 这样才能在左右孩子中选择真正优先级最高的那个。
         */
        if (right < heap->size)
        {
            void *right_ptr = y_heap_ptr(heap, right);
            void *best_ptr = y_heap_ptr(heap, best);

            if (heap->compare(right_ptr, best_ptr) < 0)
                best = right;
        }

        /*
         * 当前节点已经是三个节点中最优先的
         */
        if (best == index)
            break;

        y_heap_swap(heap, index, best);

        index = best;
    }
}

/*
 * ============================================================
 * 初始化
 * ============================================================
 */

int y_heap_init(
    y_heap *heap,
    size_t element_size,
    compare_func cmp)
{
    if (heap == NULL ||
        element_size == 0 ||
        cmp == NULL)
    {
        return Y_HEAP_ERR;
    }

    /*
     * 懒加载：
     *
     * 初始化的时候不 malloc。
     */
    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    heap->element_size = element_size;
    heap->mod_count = 0;

    heap->compare = cmp;

    heap->element_destroy_func = NULL;
    heap->element_copy_func = NULL;

    return Y_HEAP_OK;
}

/*
 * 带初始容量的初始化
 *
 * 虽然你的注释说正常 init 使用懒加载，
 * 但这个函数允许用户主动指定容量。
 */
int y_heap__init_capacity(
    y_heap *heap,
    size_t element_size,
    compare_func cmp,
    size_t capacity)
{
    if (heap == NULL ||
        element_size == 0 ||
        cmp == NULL)
    {
        return Y_HEAP_ERR;
    }

    /*
     * 防止：
     *
     * capacity * element_size
     *
     * 溢出
     */
    if (capacity != 0 &&
        element_size > SIZE_MAX / capacity)
    {
        return Y_HEAP_ERR;
    }

    heap->data = NULL;

    if (capacity > 0)
    {
        heap->data = malloc(
            capacity * element_size);

        if (heap->data == NULL)
            return Y_HEAP_ERR;
    }

    heap->size = 0;
    heap->capacity = capacity;
    heap->element_size = element_size;
    heap->mod_count = 0;

    heap->compare = cmp;

    heap->element_destroy_func = NULL;
    heap->element_copy_func = NULL;

    return Y_HEAP_OK;
}

int y_heap_set_destroy(y_heap *heap, element_destroy_func func)
{
    if (!y_heap_valid(heap))
        return Y_HEAP_ERR;

    heap->element_destroy_func = func;

    return Y_HEAP_OK;
}

int y_heap_set_copy(y_heap *heap, element_copy_func func)
{
    if (!y_heap_valid(heap))
        return Y_HEAP_ERR;

    heap->element_copy_func = func;

    return Y_HEAP_OK;
}

/*
 * ============================================================
 * size / empty
 * ============================================================
 */

size_t heap_size(y_heap *heap)
{
    if (!y_heap_valid(heap))
        return 0;

    return heap->size;
}

int y_heap_is_empty(y_heap *heap)
{
    if (!y_heap_valid(heap))
        return -1;

    return heap->size == 0;
}

/*
 * ============================================================
 * offer
 * ============================================================
 *
 * 插入：
 *
 * 1. 必要时扩容
 * 2. 把 item 放到数组末尾
 * 3. 深拷贝
 * 4. heapify_up
 */
int y_heap_offer(y_heap *heap, const void *item)
{
    if (!y_heap_valid(heap) || item == NULL)
        return Y_HEAP_ERR;

    /*
     * 无论是否扩容，都先复制一份。
     *
     * 这样可以处理：
     *
     *     int *p = y_heap_ptr(...);
     *     y_heap_offer(heap, p);
     *
     * 特别是 resize 可能导致原 data 地址失效。
     */
    void *temp = malloc(heap->element_size);

    if (temp == NULL)
        return Y_HEAP_ERR;

    memcpy(
        temp,
        item,
        heap->element_size);

    /*
     * 满了，扩容
     */
    if (heap->size >= heap->capacity)
    {
        if (y_heap_resize(heap) != Y_HEAP_OK)
        {
            free(temp);
            return Y_HEAP_ERR;
        }
    }

    /*
     * 新元素放到最后
     */
    void *dest = y_heap_ptr(heap, heap->size);

    /*
     * 如果用户提供了深拷贝函数，
     * 修复内部指针成员。
     */
    if (heap->element_copy_func)
    {
        heap->element_copy_func(
            dest,
            temp);
    }
    else
    {
        memcpy(
            dest,
            temp,
            heap->element_size);
    }

    free(temp);

    /*
     * 元素数量增加以后，
     * 新元素位于 heap->size。
     */
    heap->size++;

    /*
     * 上浮
     */
    y_heapify_up(
        heap,
        heap->size - 1);

    heap->mod_count++;

    return Y_HEAP_OK;
}

/*
 * ============================================================
 * peek
 * ============================================================
 *
 * 只查看，不删除。
 */
int y_heap_peek(y_heap *heap, void *out)
{
    if (!y_heap_valid(heap))
        return Y_HEAP_ERR;

    if (out == NULL)
        return Y_HEAP_ERR;

    if (heap->size == 0)
        return Y_HEAP_ERR;

    memcpy(
        out,
        heap->data,
        heap->element_size);

    return Y_HEAP_OK;
}

/*
 * ============================================================
 * poll
 * ============================================================
 *
 * 删除并返回堆顶。
 *
 * 特别注意：
 *
 * poll 和 remove 的所有权语义不一样。
 *
 * poll：
 *
 *     heap ---> out
 *
 * 所以不能 destroy root。
 *
 * remove：
 *
 *     heap ---> 被销毁
 *
 * 所以 remove 要 destroy。
 */
int y_heap_poll(y_heap *heap, void *out)
{
    if (!y_heap_valid(heap))
        return Y_HEAP_ERR;

    if (out == NULL)
        return Y_HEAP_ERR;

    if (heap->size == 0)
        return Y_HEAP_ERR;

    /*
     * 保存 root
     *
     * 注意不能先 destroy。
     *
     * 因为 out 要接管 root 的内容。
     */
    void *root = y_heap_ptr(heap, 0);

    memcpy(
        out,
        root,
        heap->element_size);

    /*
     * 只有一个元素
     */
    if (heap->size == 1)
    {
        heap->size = 0;
        heap->mod_count++;

        return Y_HEAP_OK;
    }

    /*
     * 把最后一个元素移动到 root
     *
     * 这里直接 memcpy 即可，因为：
     *
     * root 和 last 不重叠。
     */
    void *last = y_heap_ptr(
        heap,
        heap->size - 1);

    memcpy(
        root,
        last,
        heap->element_size);

    heap->size--;

    /*
     * root 被新的 last 元素占据，
     * 重新下沉。
     */
    y_heapify_down(heap, 0);

    heap->mod_count++;

    return Y_HEAP_OK;
}

/*
 * ============================================================
 * remove
 * ============================================================
 *
 * 删除第一个匹配元素。
 *
 * 和 poll 最大的区别：
 *
 * remove 没有 out，
 * 因此被删除元素的所有权留在 heap，
 * 必须调用 destroy。
 */
int y_heap_remove(
    y_heap *heap,
    void *item,
    int (*equals_func)(
        const void *,
        const void *))
{
    if (!y_heap_valid(heap))
        return Y_HEAP_ERR;

    if (item == NULL ||
        equals_func == NULL)
    {
        return Y_HEAP_ERR;
    }

    if (heap->size == 0)
        return Y_HEAP_ERR;

    size_t target = heap->size;

    /*
     * 找第一个匹配元素
     */
    for (size_t i = 0; i < heap->size; i++)
    {
        void *current = y_heap_ptr(heap, i);

        if (equals_func(current, item) == 0)
        {
            target = i;
            break;
        }
    }

    /*
     * 没找到
     */
    if (target == heap->size)
        return Y_HEAP_ERR;

    /*
     * 只有一个元素
     */
    if (heap->size == 1)
    {
        if (heap->element_destroy_func)
        {
            heap->element_destroy_func(
                y_heap_ptr(heap, 0));
        }

        heap->size = 0;
        heap->mod_count++;

        return Y_HEAP_OK;
    }

    /*
     * target 就是最后一个元素
     */
    if (target == heap->size - 1)
    {
        if (heap->element_destroy_func)
        {
            heap->element_destroy_func(
                y_heap_ptr(heap, target));
        }

        heap->size--;
        heap->mod_count++;

        return Y_HEAP_OK;
    }

    /*
     * target 不是最后一个元素。
     *
     * 先销毁 target 原来的元素，
     * 因为它马上会被最后一个元素覆盖。
     */
    if (heap->element_destroy_func)
    {
        heap->element_destroy_func(
            y_heap_ptr(heap, target));
    }

    /*
     * 最后一个元素移动到 target
     */
    void *dest = y_heap_ptr(heap, target);
    void *last = y_heap_ptr(
        heap,
        heap->size - 1);

    memcpy(
        dest,
        last,
        heap->element_size);

    heap->size--;

    /*
     * target 位置的新元素可能：
     *
     * 1. 应该向上
     * 2. 应该向下
     *
     * 所以不能只调用 heapify_down。
     *
     * 如果 target > 0，
     * 先和 parent 比较。
     */
    if (target > 0)
    {
        size_t parent =
            (target - 1) / 2;

        void *current =
            y_heap_ptr(heap, target);

        void *parent_ptr =
            y_heap_ptr(heap, parent);

        if (heap->compare(
                current,
                parent_ptr) < 0)
        {
            y_heapify_up(
                heap,
                target);

            heap->mod_count++;

            return Y_HEAP_OK;
        }
    }

    /*
     * 不需要上浮，
     * 那么尝试下沉。
     */
    if (target < heap->size)
    {
        y_heapify_down(
            heap,
            target);
    }

    heap->mod_count++;

    return Y_HEAP_OK;
}

/*
 * ============================================================
 * free
 * ============================================================
 */

void y_free_heap(y_heap *heap)
{
    if (heap == NULL)
        return;

    /*
     * 释放每一个元素内部的资源
     */
    if (heap->element_destroy_func)
    {
        for (size_t i = 0;
             i < heap->size;
             i++)
        {
            heap->element_destroy_func(
                y_heap_ptr(heap, i));
        }
    }

    free(heap->data);

    /*
     * 恢复到未初始化状态
     */
    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
    heap->element_size = 0;
    heap->mod_count = 0;

    heap->compare = NULL;
    heap->element_destroy_func = NULL;
    heap->element_copy_func = NULL;
}