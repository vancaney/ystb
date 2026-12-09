#ifndef Y_STACK_H
#define Y_STACK_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define YSTACK_OK 1
#define YSTACK_ERR 0
#define YSTACK_DEFAULT_CAPACITY 10

typedef struct y_stack
{
    void *data;
    size_t size;
    size_t capacity;
    size_t element_size; // 单个元素大小
    size_t mod_count;
} y_stack;

int y_stack_init_capacity(y_stack *stack, size_t element_size, size_t capacity);

int y_stack_init(y_stack *stack, size_t element_size);
// 判空
int y_stack_is_empty(y_stack *stack);

// 获取栈的大小
size_t y_stack_size(y_stack *stack);

// 入栈
int y_stack_push(y_stack *stack, void *item);

// 出栈
int y_stack_pop(y_stack *stack, void *out);

// 获取栈顶元素
int y_stack_peek(y_stack *stack, void *out);

// 释放栈（支持自定义元素释放函数）
void y_stack_free(y_stack *stack);

#endif
