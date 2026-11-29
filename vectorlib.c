/*
 * vectorlib.c — growable integer vector built from a linked list of chunks
 *
 * Author: Mackenzie Nelson
 *
 * A vector is a singly linked list of chunks, each owning a fixed-size int
 * array. Growing the vector appends a new chunk instead of reallocating and
 * copying everything, so extend is O(1) no matter how large the vector is.
 *
 *   vector ─► [ 10 20 30 ] ─► [ 40 50 60 70 ] ─► [ 80 90 ] ─► NULL
 *              chunk 0          chunk 1            chunk 2
 *              indices 0-2      indices 3-6        indices 7-8
 *
 * The trade-off is random access: finding index i means walking the chunks
 * until the one that contains it, which is O(number of chunks).
 * vector_coalesce() merges every chunk into one contiguous array, which makes
 * access O(1) again once the vector has stopped growing.
 *
 * The public API and struct definitions are in vectorlib.h.
 */

#include <limits.h>
#include "vectorlib.h"

/* ── Chunk helpers ─────────────────────────────────────────────────────── */

/* Allocates a chunk with room for n ints, zeroed if zero_fill is set.
 * Returns NULL if either allocation fails. */
static vector_chunk_t *chunk_new(unsigned int n, bool zero_fill)
{
    vector_chunk_t *chunk = malloc(sizeof *chunk);
    if (chunk == NULL) {
        return NULL;
    }

    chunk->elements = zero_fill ? calloc(n, sizeof(int)) : malloc((size_t)n * sizeof(int));
    if (chunk->elements == NULL) {
        free(chunk);
        return NULL;
    }

    chunk->num_elements = n;
    chunk->next = NULL;
    return chunk;
}

static void chunk_free_all(vector_chunk_t *chunk)
{
    while (chunk != NULL) {
        vector_chunk_t *next = chunk->next;
        free(chunk->elements);
        free(chunk);
        chunk = next;
    }
}

static void append_chunk(vector_t *vector, vector_chunk_t *chunk)
{
    if (vector->tail == NULL) {
        vector->head = chunk;
    } else {
        vector->tail->next = chunk;
    }
    vector->tail = chunk;
    vector->num_chunks++;
    vector->num_elements += chunk->num_elements;
}

/* Returns a pointer to element `index`, or NULL if it is out of range. */
static int *locate(vector_t *vector, unsigned int index)
{
    if (vector == NULL || index >= vector->num_elements) {
        return NULL;
    }

    for (vector_chunk_t *chunk = vector->head; chunk != NULL; chunk = chunk->next) {
        if (index < chunk->num_elements) {
            return &chunk->elements[index];
        }
        index -= chunk->num_elements; /* skip this chunk; index is now relative to the next */
    }
    return NULL; /* unreachable while num_elements matches the chunks */
}

/* ── Public API ────────────────────────────────────────────────────────── */

vector_t *vector_create(unsigned int initial_capacity)
{
    vector_t *vector = malloc(sizeof *vector);
    if (vector == NULL) {
        return NULL;
    }

    vector->num_chunks = 0;
    vector->num_elements = 0;
    vector->head = NULL;
    vector->tail = NULL;

    /* A capacity of 0 gives an empty vector with no chunks (no malloc(0)). */
    if (vector_extend(vector, initial_capacity, true) != 0) {
        free(vector);
        return NULL;
    }
    return vector;
}

int vector_destroy(vector_t *vector)
{
    if (vector == NULL) {
        return -1;
    }

    chunk_free_all(vector->head);
    free(vector);
    return 0;
}

int vector_extend(vector_t *vector, unsigned int num_elements, bool zero_fill)
{
    if (vector == NULL) {
        return -1;
    }
    if (num_elements == 0) {
        return 0;
    }
    /* The total size is an unsigned int; refuse to let it wrap around. */
    if (num_elements > UINT_MAX - vector->num_elements) {
        return -1;
    }

    vector_chunk_t *chunk = chunk_new(num_elements, zero_fill);
    if (chunk == NULL) {
        return -1;
    }

    append_chunk(vector, chunk);
    return 0;
}

unsigned int vector_size(vector_t *vector)
{
    return vector == NULL ? 0 : vector->num_elements;
}

int vector_extend_array(vector_t *vector, int *array, unsigned int array_size)
{
    if (vector == NULL || array == NULL) {
        return -1;
    }
    if (array_size == 0) {
        return 0;
    }

    /* No need to zero memory that is about to be overwritten. */
    if (vector_extend(vector, array_size, false) != 0) {
        return -1;
    }
    memcpy(vector->tail->elements, array, (size_t)array_size * sizeof(int));
    return 0;
}

int *vector_get(vector_t *vector, unsigned int index)
{
    return locate(vector, index);
}

int vector_set(vector_t *vector, unsigned int index, int value)
{
    int *slot = locate(vector, index);
    if (slot == NULL) {
        return -1;
    }
    *slot = value;
    return 0;
}

/*
 * Copies every chunk, in order, into one new array and replaces the chunk
 * list with a single chunk. Everything is allocated before anything is freed,
 * so if an allocation fails the vector is left exactly as it was.
 */
int vector_coalesce(vector_t *vector)
{
    if (vector == NULL) {
        return -1;
    }
    if (vector->num_chunks <= 1) {
        return 0;
    }

    vector_chunk_t *merged = chunk_new(vector->num_elements, false);
    if (merged == NULL) {
        return -1;
    }

    int *dest = merged->elements;
    for (vector_chunk_t *chunk = vector->head; chunk != NULL; chunk = chunk->next) {
        memcpy(dest, chunk->elements, (size_t)chunk->num_elements * sizeof(int));
        dest += chunk->num_elements;
    }

    chunk_free_all(vector->head);
    vector->head = merged;
    vector->tail = merged;
    vector->num_chunks = 1;
    return 0;
}
