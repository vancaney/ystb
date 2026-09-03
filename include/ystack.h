#ifndef Y_STACK_H
#define Y_STACK_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define YSTACK_OK 1
#define YSTACK_ERR 0
#define YSTACK_DEFAULT_CAPACITY 10

typedef void (*element_destroy_func)(void *element);           // 释放元素中的指针成员，默认为NULL
typedef void (*element_copy_func)(void *dst, const void *src); // 深拷贝元素中的指针成员，默认为NULL

typedef struct y_stack
{
    void *data;
    size_t size;
    size_t capacity;
    size_t element_size; // 单个元素大小
    size_t mod_count;
    element_destroy_func element_destroy_func;
    element_copy_func element_copy_func;
} y_stack;

int y_stack_init_capacity(y_stack *stack, size_t element_size, size_t capacity);

int y_stack_init(y_stack *stack, size_t element_size);
int y_stack_set_destroy(y_stack *stack, element_destroy_func func);
int y_stack_set_copy(y_stack *stack, element_copy_func func);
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
