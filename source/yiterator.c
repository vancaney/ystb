#include "yiterator.h"
#include <stdlib.h>

int y_iterator_has_next(y_iterator *it)
{
    if (it == NULL || it->has_next == NULL)
        return YITERATOR_ERROR;
    return it->has_next(it);
}

void *y_iterator_next(y_iterator *it)
{
    if (it == NULL || it->next == NULL)
        return NULL;
    return it->next(it);
}

int y_iterator_remove(y_iterator *it)
{
    if (it == NULL || it->remove == NULL)
        return YITERATOR_ERROR;
    return it->remove(it);
}

void y_iterator_destroy(y_iterator *it)
{
    if (it == NULL || it->destroy == NULL)
        return;
    return it->destroy(it);
}