#include "ynode.h"

y_node *create_node(size_t size)
{
    y_node *new_node = (y_node *)malloc(sizeof(y_node));
    if (new_node == NULL)
    {
        return NULL;
    }
    new_node->data = malloc(size);
    if (!new_node->data)
    {
        free(new_node);
        return NULL;
    }
    new_node->prev = NULL;
    new_node->next = NULL;
    return new_node;
}
