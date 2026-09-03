#include "ystack.h"

static inline int y_stack_valid(const y_stack *stack)
{
    if (stack == NULL)
        return 0;

    if (stack->size > stack->capacity)
        return 0;

    if (stack->element_size == 0)
        return 0;

    if (stack->capacity > 0 && stack->data == NULL)
        return 0;

    if (stack->capacity == 0 && stack->data != NULL)
        return 0;

    return 1;
}

static inline int y_stack_resize(y_stack *stack)
{
    if (stack == NULL)
        return YSTACK_ERR;

    size_t new_capacity;
    if (stack->capacity == 0)
    {
        new_capacity = YSTACK_DEFAULT_CAPACITY;
    }
    else
    {
        size_t growth = stack->capacity / 2;

        if (growth == 0)
            growth = 1;

        if (stack->capacity > SIZE_MAX - growth)
            return YSTACK_ERR;

        new_capacity = stack->capacity + growth;
    }
    if (new_capacity > SIZE_MAX / stack->element_size)
        return YSTACK_ERR;
    void *new_data = realloc(stack->data, new_capacity * stack->element_size);

    if (new_data == NULL)
        return YSTACK_ERR;

    stack->data = new_data;
    stack->capacity = new_capacity;

    return YSTACK_OK;
}

static inline void *y_stack_ptr(const y_stack *stack, size_t index)
{
    return (char *)stack->data + index * stack->element_size;
}

int y_stack_init_capacity(y_stack *stack, size_t element_size, size_t capacity)
{
    if (stack == NULL || element_size == 0)
        return YSTACK_ERR;
    if (capacity != 0 && element_size > SIZE_MAX / capacity)
        return YSTACK_ERR;
    if (capacity == 0)
    {
        stack->data = NULL;
    }
    else
    {
        stack->data = malloc(capacity * element_size);
        if (stack->data == NULL)
            return YSTACK_ERR;
    }
    stack->size = 0;
    stack->capacity = capacity;
    stack->element_size = element_size;
    stack->mod_count = 0;
    stack->element_destroy_func = NULL;
    stack->element_copy_func = NULL;
    return YSTACK_OK;
}
int y_stack_init(y_stack *stack, size_t element_size)
{
    return y_stack_init_capacity(stack, element_size, YSTACK_DEFAULT_CAPACITY);
}

int y_stack_set_destroy(y_stack *stack, element_destroy_func func)
{
    if (!y_stack_valid(stack))
        return YSTACK_ERR;
    stack->element_destroy_func = func;
    return YSTACK_OK;
}
int y_stack_set_copy(y_stack *stack, element_copy_func func)
{
    if (!y_stack_valid(stack))
        return YSTACK_ERR;
    stack->element_copy_func = func;
    return YSTACK_OK;
}

int y_stack_is_empty(y_stack *stack)
{
    if (stack == NULL)
        return -1;
    return stack->size == 0;
}

size_t y_stack_size(y_stack *stack)
{
    if (stack == NULL)
        return 0;
    return stack->size;
}

int y_stack_push(y_stack *stack, void *item)
{
    if (!y_stack_valid(stack) || item == NULL)
        return YSTACK_ERR; // 检查栈指针和元素指针是否为NULL

    void *dest;

    if (stack->size >= stack->capacity)
    {
        // 需要扩容，item 可能指向内部，先保存副本。主要防止自引用问题
        void *temp = malloc(stack->element_size);
        if (temp == NULL)
            return YSTACK_ERR;

        memcpy(temp, item, stack->element_size);
        int rc = y_stack_resize(stack);
        if (rc != YSTACK_OK)
        {
            free(temp);
            return YSTACK_ERR;
        }
        dest = y_stack_ptr(stack, stack->size);
        if (stack->element_copy_func)
            stack->element_copy_func(dest, temp);
        else
            memcpy(dest, temp, stack->element_size);

        free(temp);
    }
    else
    {
        // 不扩容，目标与源地址不重叠，直接复制
        dest = y_stack_ptr(stack, stack->size);

        if (stack->element_copy_func)
            stack->element_copy_func(dest, item);
        else
            memcpy(dest, item, stack->element_size);
    }

    stack->size++; // 增加栈的大小
    stack->mod_count++;
    return YSTACK_OK; // 入栈成功
}

int y_stack_pop(y_stack *stack, void *out)
{
    if (!y_stack_valid(stack) || out == NULL || y_stack_is_empty(stack))
        return YSTACK_ERR; // 检查栈指针、data数组和栈大小是否有效

    void *src = y_stack_ptr(stack, stack->size - 1);
    memcpy(out, src, stack->element_size);
    stack->size--; // 减少栈的大小
    stack->mod_count++;
    return YSTACK_OK;
}

int y_stack_peek(y_stack *stack, void *out)
{
    if (!y_stack_valid(stack) || out == NULL || y_stack_is_empty(stack))
        return YSTACK_ERR;
    void *src = y_stack_ptr(stack, stack->size - 1);
    memcpy(out, src, stack->element_size);
    return YSTACK_OK;
}

void y_stack_free(y_stack *stack)
{
    if (stack == NULL)
        return;

    // 如果有元素销毁函数，释放每个元素持有的资源
    if (stack->element_destroy_func)
    {
        for (size_t i = 0; i < stack->size; i++)
        {
            stack->element_destroy_func(y_stack_ptr(stack, i));
        }
    }

    // 释放底层数组内存
    free(stack->data);
    stack->data = NULL;
    stack->size = 0;
    stack->capacity = 0;
    stack->element_size = 0;
    stack->mod_count = 0;
    stack->element_destroy_func = NULL;
    stack->element_copy_func = NULL;
}