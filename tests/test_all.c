
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "yarraylist.h"
#include "ydoublylinkedlist.h"
#include "yhashmap.h"
#include "yhashset.h"
#include "yheap.h"
#include "ypriorityqueue.h"
#include "ystack.h"
#include "yiterator.h"

static int tests_run = 0;
static int tests_failed = 0;

#define CHECK(cond) do { \
    tests_run++; \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        tests_failed++; \
    } \
} while (0)

static int int_cmp(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int str_ptr_cmp(const void *a, const void *b)
{
    const char *x = *(const char * const *)a;
    const char *y = *(const char * const *)b;
    return strcmp(x, y);
}

static size_t constant_hash(const void *data, size_t len)
{
    (void)data;
    (void)len;
    return 1;
}

typedef struct {
    char *name;
    int age;
} person;

static void test_arraylist(void)
{
    CHECK(y_arraylist_size(NULL) == 0);

    y_arraylist list;
    CHECK(y_arraylist_init(&list, sizeof(int)) == YARRAYLIST_OK);
    CHECK(y_arraylist_add(&list, NULL) == YARRAYLIST_ERROR);
    CHECK(y_arraylist_is_empty(&list) == YARRAYLIST_ISTEMPTY);
    CHECK(y_arraylist_size(&list) == 0);

    for (int i = 0; i < 25; ++i)
        CHECK(y_arraylist_add(&list, &i) == YARRAYLIST_OK);

    CHECK(y_arraylist_size(&list) == 25);
    CHECK(*(int *)y_arraylist_front(&list) == 0);
    CHECK(*(int *)y_arraylist_back(&list) == 24);

    int value = 99;
    CHECK(y_arraylist_insert(&list, 0, &value) == YARRAYLIST_OK);
    CHECK(*(int *)y_arraylist_get(&list, 0) == 99);
    CHECK(y_arraylist_insert(&list, list.size, &value) == YARRAYLIST_OK);
    CHECK(*(int *)y_arraylist_back(&list) == 99);

    value = 55;
    CHECK(y_arraylist_set(&list, 1, &value) == YARRAYLIST_OK);
    CHECK(*(int *)y_arraylist_get(&list, 1) == 55);

    CHECK(y_arraylist_contains(&list, &value, int_cmp) == YARRAYLIST_CONTAINS);
    int missing = -100;
    CHECK(y_arraylist_contains(&list, &missing, int_cmp) == YARRAYLIST_NOTCONTAINS);

    CHECK(y_arraylist_remove(&list, 0) == YARRAYLIST_OK);
    CHECK(*(int *)y_arraylist_get(&list, 0) == 55);

    int detached = 0;
    CHECK(y_arraylist_detach(&list, 0, &detached) == YARRAYLIST_OK);
    CHECK(detached == 55);
    CHECK(y_arraylist_size(&list) == 25);

    // 拒绝从数据区外开始、但与数据区部分重叠的 detach 输出缓冲区。
    unsigned char overlap_storage[sizeof(int) + 1] = {0};
    y_arraylist overlap_list = {
        .data = overlap_storage + 1,
        .capacity = 1,
        .size = 1,
        .element_size = sizeof(int),
        .mod_count = 0,
    };
    int overlap_value = 7;
    memcpy(overlap_list.data, &overlap_value, sizeof(overlap_value));
    CHECK(y_arraylist_detach(&overlap_list, 0, overlap_storage) == YARRAYLIST_ERROR);
    CHECK(y_arraylist_size(&overlap_list) == 1);
    CHECK(y_arraylist_detach(&overlap_list, 0, (char *)overlap_list.data + 1) == YARRAYLIST_ERROR);

    y_arraylist invalid_list = {
        .data = NULL,
        .capacity = 0,
        .size = 1,
        .element_size = sizeof(int),
        .mod_count = 0,
    };
    CHECK(y_arraylist_size(&invalid_list) == 0);

    int values[] = {5, 1, 4, 2, 3};
    y_arraylist sorted;
    CHECK(y_arraylist_init_capacity(&sorted, sizeof(int), 2) == YARRAYLIST_OK);
    for (size_t i = 0; i < 5; ++i)
        CHECK(y_arraylist_add(&sorted, &values[i]) == YARRAYLIST_OK);
    y_arraylist_sort(&sorted, int_cmp);
    for (int i = 0; i < 5; ++i)
        CHECK(*(int *)y_arraylist_get(&sorted, (size_t)i) == i + 1);

    int partial[] = {9, 5, 4, 3, 8};
    y_arraylist_clear(&sorted);
    for (size_t i = 0; i < 5; ++i)
        CHECK(y_arraylist_add(&sorted, &partial[i]) == YARRAYLIST_OK);
    y_arraylist_sort_particular(&sorted, 1, 3, int_cmp);
    int expected[] = {9, 3, 4, 5, 8};
    for (size_t i = 0; i < 5; ++i)
        CHECK(*(int *)y_arraylist_get(&sorted, i) == expected[i]);

    CHECK(y_arraylist_trim_to_size(&sorted) == YARRAYLIST_OK);
    CHECK(sorted.capacity == sorted.size);

    y_arraylist* clone = y_arraylist_clone(&sorted);
    CHECK(clone->size == sorted.size);
    for (size_t i = 0; i < clone->size; ++i)
        CHECK(*(int *)y_arraylist_get(clone, i) == *(int *)y_arraylist_get(&sorted, i));

    CHECK(y_arraylist_get(&list, list.size) == NULL);
    CHECK(y_arraylist_insert(&list, list.size + 1, &value) == YARRAYLIST_ERROR);
    CHECK(y_arraylist_set(&list, list.size, &value) == YARRAYLIST_ERROR);

    y_arraylist_free(clone);
    y_arraylist_free(&sorted);
    y_arraylist_free(&list);

    y_arraylist people;
    CHECK(y_arraylist_init(&people, sizeof(person)) == YARRAYLIST_OK);
    person p = { strdup("Alice"), 30 };
    CHECK(y_arraylist_add(&people, &p) == YARRAYLIST_OK);
    person *stored = y_arraylist_get(&people, 0);
    CHECK(stored != NULL && stored->name == p.name && strcmp(stored->name, "Alice") == 0 && stored->age == 30);
    y_arraylist *people_clone = y_arraylist_clone(&people);
    CHECK(people_clone != NULL);
    if (people_clone != NULL) {
        person *cloned = y_arraylist_get(people_clone, 0);
        CHECK(cloned != NULL && cloned->name == p.name && cloned->age == 30);
        y_arraylist_free(people_clone);
        free(people_clone);
    }
    y_arraylist_free(&people);
    free(p.name); // list 只做浅拷贝，指针所有权由调用方管理。
}

static void test_dlist(void)
{
    y_doubly_linked_list list;
    y_dlist_init(&list, sizeof(int));
    int a = 2, b = 1, c = 3;
    y_dlist_insert_head(&list, NULL);
    y_dlist_insert_tail(&list, NULL);
    CHECK(y_dlist_length(&list) == 0);
    y_dlist_insert_head(&list, &a);
    y_dlist_insert_head(&list, &b);
    y_dlist_insert_tail(&list, &c);
    CHECK(y_dlist_length(&list) == 3);
    CHECK(*(int *)y_dlist_get(&list, 0) == 1);
    CHECK(*(int *)y_dlist_get(&list, 1) == 2);
    CHECK(*(int *)y_dlist_get(&list, 2) == 3);

    y_dlist_delete(&list, 1);
    CHECK(y_dlist_length(&list) == 2);
    CHECK(*(int *)y_dlist_get(&list, 1) == 3);
    y_dlist_delete(&list, 0);
    y_dlist_delete(&list, 0);
    CHECK(y_dlist_length(&list) == 0);
    CHECK(list.head == NULL && list.tail == NULL);
    y_dlist_insert_tail(&list, &a);
    CHECK(y_dlist_get(&list, 0) != NULL && *(int *)y_dlist_get(&list, 0) == a);

    int vals[] = {5, 1, 4, 2, 3};
    y_doubly_linked_list sorted;
    y_dlist_init(&sorted, sizeof(int));
    for (size_t i = 0; i < 5; ++i)
        y_dlist_insert_tail(&sorted, &vals[i]);
    y_dlist_sort(&sorted, int_cmp);
    for (size_t i = 0; i < 5; ++i)
        CHECK(*(int *)y_dlist_get(&sorted, i) == (int)i + 1);

    int vals2[] = {9, 5, 4, 3, 8};
    y_dlist_free(&sorted);
    y_dlist_init(&sorted, sizeof(int));
    for (size_t i = 0; i < 5; ++i)
        y_dlist_insert_tail(&sorted, &vals2[i]);
    y_dlist_sort_particular(&sorted, 1, 3, int_cmp);
    int expected[] = {9, 3, 4, 5, 8};
    for (size_t i = 0; i < 5; ++i)
        CHECK(*(int *)y_dlist_get(&sorted, i) == expected[i]);

    CHECK(y_dlist_get(&sorted, 5) == NULL);
    y_dlist_delete(&sorted, 99);
    CHECK(y_dlist_length(&sorted) == 5);

    y_doubly_linked_list people;
    y_dlist_init(&people, sizeof(person));
    person p = {strdup("Bob"), 40};
    y_dlist_insert_tail(&people, &p);
    person *stored = y_dlist_get(&people, 0);
    CHECK(stored != NULL && strcmp(stored->name, "Bob") == 0 && stored->age == 40);
    y_dlist_delete(&people, 0);
    free(p.name); // 默认按字节浅拷贝，指针由调用方管理。
    y_dlist_free(&people);

    y_dlist_free(&sorted);
    y_dlist_free(&list);
}

static void test_hashmap(void)
{
    y_hashmap map;
    CHECK(y_hashmap_init(&map, sizeof(int), sizeof(int), constant_hash, int_cmp) == YHASHMAP_OK);

    for (int i = 0; i < 300; ++i)
        CHECK(y_hashmap_put(&map, &i, &i) == YHASHMAP_OK);

    CHECK(y_hashmap_getsize(&map) == 300);
    for (int i = 0; i < 300; ++i) {
        int *p = y_hashmap_get(&map, &i);
        CHECK(p != NULL && *p == i);
        CHECK(y_hashmap_contains_key(&map, &i) == CONTAINS_KEY);
    }

    int update = 999;
    int key = 10;
    CHECK(y_hashmap_put(&map, &key, &update) == YHASHMAP_OK);
    CHECK(*(int *)y_hashmap_get(&map, &key) == 999);
    CHECK(y_hashmap_getsize(&map) == 300);

    CHECK(y_hashmap_remove(&map, &key) == YHASHMAP_OK);
    CHECK(y_hashmap_get(&map, &key) == NULL);
    CHECK(y_hashmap_contains_key(&map, &key) == NOTCONTAINS_KEY);
    CHECK(y_hashmap_remove(&map, &key) == YHASHMAP_ERROR);

    y_iterator *it = hashmap_iterator(&map);
    CHECK(it != NULL);
    size_t seen = 0;
    while (y_iterator_has_next(it) == YITERATOR_OK) {
        entry *e = y_iterator_next(it);
        CHECK(e != NULL);
        if (e != NULL) {
            seen++;
            if (*(int *)e->key % 2 == 0) {
                CHECK(y_iterator_remove(it) == YITERATOR_OK);
                CHECK(y_iterator_remove(it) == YITERATOR_ERROR);
            }
        }
    }
    CHECK(seen == 299);
    CHECK(y_hashmap_getsize(&map) == 150);
    y_iterator_destroy(it);

    it = hashmap_iterator(&map);
    CHECK(it != NULL);
    int extra_key = 1000, extra_value = 1000;
    CHECK(y_hashmap_put(&map, &extra_key, &extra_value) == YHASHMAP_OK);
    CHECK(y_iterator_has_next(it) == YITERATOR_MODIFIED);
    y_iterator_destroy(it);

    CHECK(y_hashmap_clear(&map) == YHASHMAP_OK);
    CHECK(y_hashmap_getsize(&map) == 0);
    y_free_hashmap(&map);

    y_hashmap strmap;
    CHECK(y_hashmap_init(&strmap, sizeof(char *), sizeof(int), NULL, str_ptr_cmp) == YHASHMAP_OK);
    char *k1 = "one", *k2 = "two";
    int v1 = 1, v2 = 2;
    CHECK(y_hashmap_put(&strmap, &k1, &v1) == YHASHMAP_OK);
    CHECK(y_hashmap_put(&strmap, &k2, &v2) == YHASHMAP_OK);
    CHECK(*(int *)y_hashmap_get(&strmap, &k1) == 1);
    y_free_hashmap(&strmap);
}

static void test_hashset(void)
{
    y_hashset set;
    CHECK(y_hashset_init(&set, sizeof(int), constant_hash, int_cmp) == YHASHMAP_OK);
    for (int i = 0; i < 200; ++i)
        CHECK(y_hashset_insert(&set, &i) == YHASHMAP_OK);
    CHECK(y_hashset_getsize(&set) == 200);
    CHECK(y_hashset_contains(&set, &(int){100}) == CONTAINS_KEY);
    CHECK(y_hashset_remove(&set, &(int){100}) == YHASHMAP_OK);
    CHECK(y_hashset_contains(&set, &(int){100}) == NOTCONTAINS_KEY);
    CHECK(y_hashset_getsize(&set) == 199);
    CHECK(y_hashset_clear(&set) == YHASHMAP_OK);
    CHECK(y_hashset_getsize(&set) == 0);
    y_free_hashset(&set);
}

static void test_heap(void)
{
    y_heap heap;
    CHECK(y_heap_init(&heap, sizeof(int), int_cmp) == Y_HEAP_OK);
    int top;
    CHECK(y_heap_peek(&heap, &top) == Y_HEAP_ERR);
    CHECK(y_heap_offer(&heap, NULL) == Y_HEAP_ERR);
    int vals[] = {5, 1, 9, 2, 7, 3, 8, 4, 6, 0, 10, -1};
    for (size_t i = 0; i < sizeof(vals) / sizeof(vals[0]); ++i)
        CHECK(y_heap_offer(&heap, &vals[i]) == Y_HEAP_OK);
    CHECK(y_heap_is_empty(&heap) == 0);
    CHECK(heap_size(&heap) == 12);

    CHECK(y_heap_peek(&heap, &top) == Y_HEAP_OK && top == -1);
    for (int expected = -1; expected <= 10; ++expected) {
        CHECK(y_heap_poll(&heap, &top) == Y_HEAP_OK);
        CHECK(top == expected);
    }
    CHECK(y_heap_is_empty(&heap) == 1);
    CHECK(y_heap_poll(&heap, &top) == Y_HEAP_ERR);
    y_free_heap(&heap);

    CHECK(y_heap_init(&heap, sizeof(int), int_cmp) == Y_HEAP_OK);
    for (int i = 20; i >= 0; --i)
        CHECK(y_heap_offer(&heap, &i) == Y_HEAP_OK);
    int target = 10;
    CHECK(y_heap_remove(&heap, &target, int_cmp) == Y_HEAP_OK);
    target = 0;
    CHECK(y_heap_remove(&heap, &target, int_cmp) == Y_HEAP_OK);
    target = 20;
    CHECK(y_heap_remove(&heap, &target, int_cmp) == Y_HEAP_OK);
    target = 100;
    CHECK(y_heap_remove(&heap, &target, int_cmp) == Y_HEAP_ERR);
    int previous = -1000000;
    while (!y_heap_is_empty(&heap)) {
        CHECK(y_heap_poll(&heap, &top) == Y_HEAP_OK);
        CHECK(top >= previous);
        previous = top;
    }
    y_free_heap(&heap);

    CHECK(y_heap__init_capacity(&heap, sizeof(int), int_cmp, 1) == Y_HEAP_OK);
    int four = 4;
    CHECK(y_heap_offer(&heap, &four) == Y_HEAP_OK);
    CHECK(y_heap_offer(&heap, heap.data) == Y_HEAP_OK); // 扩容时来源指向堆内存。
    CHECK(heap_size(&heap) == 2);
    CHECK(y_heap_poll(&heap, &top) == Y_HEAP_OK && top == 4);
    CHECK(y_heap_poll(&heap, &top) == Y_HEAP_OK && top == 4);
    y_free_heap(&heap);

    CHECK(y_heap_init(&heap, sizeof(char *), str_ptr_cmp) == Y_HEAP_OK);
    char *owned_name = strdup("heap-item");
    CHECK(owned_name != NULL);
    if (owned_name != NULL) {
        CHECK(y_heap_offer(&heap, &owned_name) == Y_HEAP_OK);
        char *name_out = NULL;
        CHECK(y_heap_peek(&heap, &name_out) == Y_HEAP_OK && name_out == owned_name);
        CHECK(y_heap_poll(&heap, &name_out) == Y_HEAP_OK && name_out == owned_name);
        y_free_heap(&heap);
        free(owned_name); // heap 浅拷贝 char*，不负责释放字符串。
    } else {
        y_free_heap(&heap);
    }
}

static void test_priority_queue(void)
{
    y_priority_queue q;
    CHECK(y_priority_queue_init(&q, sizeof(int), int_cmp) == Y_HEAP_OK);
    int vals[] = {4, 1, 7, 2, 9, 3};
    for (size_t i = 0; i < 6; ++i)
        CHECK(y_priority_queue_offer(&q, &vals[i]) == Y_HEAP_OK);
    int out;
    int expected[] = {1, 2, 3, 4, 7, 9};
    for (size_t i = 0; i < 6; ++i) {
        CHECK(y_priority_queue_peek(&q, &out) == Y_HEAP_OK && out == expected[i]);
        CHECK(y_priority_queue_poll(&q, &out) == Y_HEAP_OK && out == expected[i]);
    }
    CHECK(y_priority_queue_is_empty(&q) == 1);
    CHECK(y_priority_queue_poll(&q, &out) == Y_HEAP_ERR);
    y_priority_queue_free(&q);
}

static void test_stack(void)
{
    y_stack stack;
    CHECK(y_stack_init_capacity(&stack, sizeof(int), 1) == YSTACK_OK);
    for (int i = 0; i < 50; ++i)
        CHECK(y_stack_push(&stack, &i) == YSTACK_OK);
    CHECK(y_stack_size(&stack) == 50);
    int out;
    CHECK(y_stack_peek(&stack, &out) == YSTACK_OK && out == 49);
    for (int expected = 49; expected >= 0; --expected) {
        CHECK(y_stack_pop(&stack, &out) == YSTACK_OK);
        CHECK(out == expected);
    }
    CHECK(y_stack_is_empty(&stack) == 1);
    CHECK(y_stack_pop(&stack, &out) == YSTACK_ERR);
    y_stack_free(&stack);
}

int main(void)
{
    test_arraylist();
    test_dlist();
    test_hashmap();
    test_hashset();
    test_heap();
    test_priority_queue();
    test_stack();

    printf("Tests run: %d\n", tests_run);
    printf("Tests failed: %d\n", tests_failed);
    if (tests_failed == 0)
        printf("ALL TESTS PASSED\n");
    return tests_failed == 0 ? 0 : 1;
}
