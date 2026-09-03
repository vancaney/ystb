#ifndef YNODE_H
#define YNODE_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct y_node
{
    void* data;
    struct y_node* prev;
    struct y_node* next;
} y_node;

y_node* create_node(size_t size);

#endif