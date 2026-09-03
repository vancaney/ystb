#ifndef YITERATOR_H
#define YITERATOR_H
#include <stddef.h>
/*
 * 返回：
 * YITERATOR_OK       操作成功
 * YITERATOR_ERROR    参数错误
 * YITERATOR_END      没有下一个元素
 * YITERATOR_MODIFIED 容器在 iterator 外部被修改
 */
#define YITERATOR_OK 1
#define YITERATOR_ERROR 0
#define YITERATOR_END -1
#define YITERATOR_MODIFIED -2
typedef struct y_iterator y_iterator;

typedef int (*y_iterator_has_next_func)(y_iterator *it);
typedef void *(*y_iterator_next_func)(y_iterator *it);
typedef int (*y_iterator_remove_func)(y_iterator *it);
typedef void (*y_iterator_destroy_func)(y_iterator *it);

struct y_iterator
{
    void *container;
    void *state; // 容器存储元素的结构

    y_iterator_has_next_func has_next;
    y_iterator_next_func next;
    y_iterator_remove_func remove;
    y_iterator_destroy_func destroy;
};
int y_iterator_has_next(y_iterator *it);

void *y_iterator_next(y_iterator *it);

int y_iterator_remove(y_iterator *it);

void y_iterator_destroy(y_iterator *it);

#endif