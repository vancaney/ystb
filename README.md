# My C Data Structure

A generic data structure library written in C.

The project uses `void *`, element sizes, comparison functions, and byte-wise element copies to provide reusable containers without relying on C++ templates. The stack also supports optional element copy/destroy callbacks.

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
├── build.sh              # Build, test and sanitizer entry point
└── README.md
```

## Build

`./build.sh` and `./build.sh build` expect a `main.c` file in the repository root. This repository does not currently include one, so those commands fail until an application entry point is added. To build and run the full test suite, use `./build.sh test` as described below. The script selects the platform-specific `qsort_r` feature definition and includes `<stdint.h>` during compilation.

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
- Shallow copy of pointer-containing elements
- Partial-overlap rejection for detach output buffers

### Doubly Linked List

- Head insertion
- Tail insertion
- Get
- Delete
- Full sorting
- Partial sorting
- Boundary cases
- Null insert handling
- Head and tail deletion
- Shallow copy of pointer-containing elements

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
- Heap growth when an inserted value points into heap storage
- Shallow copy of pointer-containing elements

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
```

For example:

```c
y_arraylist list;

y_arraylist_init(&list, sizeof(int));

int value = 42;
y_arraylist_add(&list, &value);
```

ArrayList, Doubly Linked List, Heap, and Priority Queue copy elements as raw bytes. For structures containing pointers, the caller is responsible for managing pointer ownership and lifetime. The Stack supports optional copy/destroy callbacks.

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
y_iterator *it = hashmap_iterator(&hashmap);
y_hashmap_foreach(e, it)
{
    /* use e */

    /* y_iterator_remove(it); */
}
y_iterator_destroy(it);
```

## Memory Model

The containers store copies of fixed-size element data. ArrayList, Doubly Linked List, Heap, and Priority Queue use byte-wise shallow copies and do not release pointer members when elements are removed or containers are freed. The caller must manage those resources. Stack supports optional callbacks to copy and release element-owned resources.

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
./build.sh              # build main (requires a root-level main.c)
./build.sh test         # build and run tests
./build.sh sanitize     # ASan + UBSan test run
./build.sh clean        # clean generated binaries
./build.sh rebuild      # clean and rebuild
```

## Scope

This repository is primarily a C data-structure implementation and learning project. The test suite exercises the public container APIs, including boundary and memory ownership behavior.

## License

No license has been specified for this repository yet.
