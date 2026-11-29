# Chunked Vector

A growable integer array ("vector") in C, built as a linked list of fixed-size chunks. Growing it adds a new chunk instead of reallocating and copying the existing data, so appends stay fast no matter how large the vector gets. Passes **10/10** of the course tests and runs clean under **Valgrind**, with no leaks or invalid accesses.

## How It Works

```
vector ─► [ 10 20 30 ] ─► [ 40 50 60 70 ] ─► [ 80 90 ] ─► NULL
           chunk 0          chunk 1            chunk 2
           indices 0–2      indices 3–6        indices 7–8
```

A typical dynamic array like C++'s `std::vector` keeps all its elements in one block of memory. When it runs out of room, it allocates a bigger block and copies everything over. This vector takes the opposite approach:

| Operation | Cost | Why |
|---|---|---|
| `vector_extend` / `vector_extend_array` | O(1) chunks touched | Adds a new chunk at the tail. Existing data never moves. |
| `vector_get` / `vector_set` | O(number of chunks) | Walks the chunk list until it reaches the chunk that holds the index |
| `vector_coalesce` | O(n) once | Merges every chunk into one contiguous array, so lookups become O(1) |

The usual pattern is to grow the vector in chunks while you're building it, then call `vector_coalesce()` once it stops growing so lookups are fast from then on.

Because existing data never moves when the vector grows, a pointer from `vector_get()` stays valid through any number of extends. It only becomes invalid after `vector_coalesce()` or `vector_destroy()`.

## API

```c
vector_t *vector_create(unsigned int initial_capacity);          // zero-filled
int       vector_destroy(vector_t *vector);

int       vector_extend(vector_t *vector, unsigned int n, bool zero_fill);
int       vector_extend_array(vector_t *vector, int *array, unsigned int n);

int      *vector_get(vector_t *vector, unsigned int index);      // NULL if out of range
int       vector_set(vector_t *vector, unsigned int index, int value);
unsigned  vector_size(vector_t *vector);

int       vector_coalesce(vector_t *vector);
```

The functions that return `int` return 0 on success and -1 on failure (a NULL vector, an out-of-range index, or a failed allocation). Full documentation is in `vectorlib.h`.

```c
vector_t *v = vector_create(3);
int more[] = {40, 50, 60, 70};
vector_extend_array(v, more, 4);   // now 7 elements in 2 chunks
vector_set(v, 0, 10);
vector_coalesce(v);                // 1 chunk, same 7 values in the same order
printf("%d\n", *vector_get(v, 4)); // 50
vector_destroy(v);
```

## Implementation Notes

- **Shared helpers.** One function builds chunks and one finds where an index lives. Every public function goes through them, so the allocation and indexing logic is written exactly once.
- **Failures leave the vector unchanged.** `vector_coalesce()` allocates the merged chunk before freeing anything, so if the allocation fails, the vector is left exactly as it was. Every failure path frees whatever it had already allocated.
- **Overflow check.** Sizes are `unsigned int`, so `vector_extend()` refuses to grow the vector if the total size would wrap around.
- **No wasted zeroing.** `vector_extend_array()` doesn't zero the new chunk, since it's about to copy the array over it anyway.

## Testing

```bash
make check      # builds and runs the test driver (10 test groups)
make valgrind   # runs the driver under Valgrind with full leak checking
```

## Key Files

| File | Description |
|---|---|
| `vectorlib.c` | Implementation (this project) |
| `vectorlib.h` | Public API and struct definitions (provided by the course) |
| `driver.c`, `grade_valgrind.sh` | Test driver and Valgrind check (provided by the course) |

## Acknowledgments

Built for CMPSC 311 (Systems Programming) at Penn State. The header, test driver, and Valgrind script were provided by the course.
