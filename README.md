# My C Data Structure

A generic data structure library written in C.

The project uses `void *`, element sizes, comparison functions, and optional copy/destroy callbacks to provide reusable containers without relying on C++ templates.

## Data Structures

- ArrayList
- Doubly Linked List
- HashMap
- HashSet
- Heap
- Priority Queue
- Stack
- Iterator

## Project Structure

```text
mycdatastructure/
├── include/              # Public headers
├── source/               # Implementations
├── tests/
│   └── test_all.c        # Test suite
├── main.c                # Example/demo program
├── build.sh              # Build, test and sanitizer entry point
└── README.md
```

## Build

The default command builds the existing `main.c` program:

```bash
./build.sh
```

or:

```bash
./build.sh build
```

The script automatically selects the platform-specific `qsort_r` feature definition and supplies `<stdint.h>` during compilation. This keeps the existing source files unchanged.

## Test

Run the complete test suite:

```bash
./build.sh test
```

The test suite covers:

### ArrayList

- Initialization
- Dynamic growth
- Add / insert / set
- Get / front / back
- Contains
- Remove / detach
- Full sorting
- Partial sorting
- Trim to size
- Clone
- Empty and boundary cases
- Copy/destroy callbacks

### Doubly Linked List

- Head insertion
- Tail insertion
- Get
- Delete
- Full sorting
- Partial sorting
- Boundary cases
- Copy/destroy callbacks

### HashMap

- Initialization
- Insert / get
- Duplicate-key update
- Contains
- Remove
- Clear
- String keys
- Heavy collision testing
- Resize and rehash
- Iterator traversal
- Iterator removal
- Consecutive iterator removal protection
- Concurrent modification detection

### HashSet

- Insert
- Contains
- Remove
- Clear
- Size
- Collision-heavy insertion

### Heap

- Insert
- Peek
- Poll
- Empty behavior
- Ordered removal
- Arbitrary element removal

### Priority Queue

- Offer
- Peek
- Poll
- Priority ordering
- Empty behavior

### Stack

- Push
- Peek
- Pop
- Dynamic growth
- LIFO ordering
- Empty behavior

## Sanitizers

Run the test suite with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
./build.sh sanitize
```

This is intended to catch memory errors and undefined behavior while exercising the containers.

## API Design

The containers are designed around C's generic programming techniques:

```c
void *data;
size_t element_size;
```

and function pointers for operations such as:

```c
compare_func
element_copy_func
element_destroy_func
```

For example:

```c
y_arraylist list;

y_arraylist_init(&list, sizeof(int));

int value = 42;
y_arraylist_add(&list, &value);
```

For structures containing owned pointers, optional copy/destroy callbacks can be supplied so the container can perform the appropriate object-level operations.

## HashMap

The HashMap uses separate chaining:

```text
bucket[]
   |
   +--> entry -> entry -> entry
   |
   +--> entry
   |
   +--> NULL
```

The default hash function is FNV-1a. A custom hash function and comparison function can also be supplied.

The map automatically grows when its load factor reaches the configured threshold.

## Iterator

The iterator interface provides:

```c
y_iterator_has_next()
y_iterator_next()
y_iterator_remove()
y_iterator_destroy()
```

HashMap iterators also track `mod_count` so that external modifications can invalidate an iterator.

Example:

```c
y_iterator *it = hashmap_iterator(&map);

while (y_iterator_has_next(it)) {
    entry *e = y_iterator_next(it);

    /* use e */

    /* y_iterator_remove(it); */
}

y_iterator_destroy(it);
```

## Memory Model

The current containers store copies of fixed-size element data.

When no copy callback is supplied, copying is byte-wise. Therefore, structures containing pointers are shallow-copied unless an appropriate copy callback is configured.

For containers that support copy/destroy callbacks:

- the copy callback is responsible for establishing the element's owned resources;
- the destroy callback is responsible for releasing resources owned by the element;
- APIs that return an element to the caller follow the ownership semantics defined by the existing implementation.

HashMap allocates and owns its stored key/value buffers internally and releases them when entries are removed, cleared, or when the map is freed.

## Complexity

Typical complexity:

| Container | Operation | Complexity |
|---|---|---:|
| ArrayList | Get | O(1) |
| ArrayList | Add (amortized) | O(1) |
| ArrayList | Insert / Remove | O(n) |
| Doubly Linked List | Get | O(n) |
| Doubly Linked List | Head/Tail Insert | O(1) |
| HashMap | Get / Put / Remove | O(1) average |
| HashMap | Get / Put / Remove | O(n) worst case |
| HashSet | Insert / Contains / Remove | O(1) average |
| Heap | Offer | O(log n) |
| Heap | Poll | O(log n) |
| Heap | Peek | O(1) |
| Priority Queue | Offer | O(log n) |
| Priority Queue | Poll | O(log n) |
| Stack | Push (amortized) | O(1) |
| Stack | Pop / Peek | O(1) |

Sorting operations are generally O(n log n).

## Development Commands

```bash
./build.sh              # build main
./build.sh test         # build and run tests
./build.sh sanitize     # ASan + UBSan test run
./build.sh clean        # clean generated binaries
./build.sh rebuild      # clean and rebuild
```

## Scope

This repository is primarily a C data-structure implementation and learning project. The test suite validates the existing public APIs without changing the container implementations.

## License

No license has been specified for this repository yet.
