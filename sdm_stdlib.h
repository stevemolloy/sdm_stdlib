#ifndef _SDM_STDLIB_H_
#define _SDM_STDLIB_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

typedef struct SDM_MemArena SDM_MemArena;

struct SDM_MemArena {
  size_t capacity;
  size_t used;
  void *memory;
  SDM_MemArena *next;
};

// TODO: Add memory bookmark/rewind functionality
void sdm_arena_init(SDM_MemArena *arena, size_t capacity);
void *sdm_arena_alloc(SDM_MemArena *arena, size_t size);
void sdm_arena_destroy(SDM_MemArena *arena);

#endif /* _SDM_STDLIB_H_ */

#ifdef SDM_STDLIB_IMPLEMENTATION

#define SDM_ARENA_ALIGN 0x20
#define SDM_ARENA_DEFAULT_CAP (8 * 1024 * 1024)

void sdm_arena_init(SDM_MemArena *arena, size_t capacity) {
  arena->used = 0;
  arena->capacity = capacity;
  arena->memory = malloc(capacity);
  if (arena->memory == NULL) {
    fprintf(stderr, "ERR: Arena initialisation failed\n");
    exit(1);
  }
  memset(arena->memory, 0, capacity);

  arena->next = malloc(sizeof(SDM_MemArena));
  if (arena->next == NULL) {
      fprintf(stderr, "ERR: Memory error.\n");
      exit(1);
  }
  memset(arena->next, 0, sizeof(*arena->next));
}

void *sdm_arena_alloc(SDM_MemArena *arena, size_t size) {
  if (arena->memory == NULL) {
    if (arena->capacity == 0) {
	arena->capacity = SDM_ARENA_DEFAULT_CAP;
    }
    sdm_arena_init(arena, arena->capacity);
  }

  size_t remainder = size % SDM_ARENA_ALIGN;
  if (remainder != 0)
    size = ((size / SDM_ARENA_ALIGN) + 1) * SDM_ARENA_ALIGN;

  // TODO: The following line contains a bug since since could still be zero
  if (arena->used + size > arena->capacity) {
    assert(arena->next != NULL);
    if (arena->next->capacity == 0) {
      arena->next->capacity = (size > arena->capacity) ? size : arena->capacity;
    }
    return sdm_arena_alloc(arena->next, size);
  }
  
  void *ret_val = arena->memory + arena->used;
  arena->used += (size == 0) ? SDM_ARENA_ALIGN : size;
  return ret_val;
}

void sdm_arena_destroy(SDM_MemArena *arena) {
  if (arena->next->memory != NULL) {
    sdm_arena_destroy(arena->next);
  }
  assert(arena->next != NULL);
  free(arena->next);
  arena->capacity = 0;
  free(arena->memory);
}

#endif // SDM_STDLIB_IMPLEMENTATION
