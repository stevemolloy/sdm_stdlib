#ifndef _SDM_STDLIB_H_
#define _SDM_STDLIB_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct SDM_MemArena {
  size_t capacity;
  size_t used;
  void *memory;
  // TODO: Linked list of arenas
} SDM_MemArena;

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
}

void *sdm_arena_alloc(SDM_MemArena *arena, size_t size) {
  // TODO: Extend to "next" arena if needed

  if (arena->memory == NULL) {
    if (arena->capacity == 0) {
	arena->capacity = SDM_ARENA_DEFAULT_CAP;
    }
    sdm_arena_init(arena, arena->capacity);
  }

  size_t remainder = size % SDM_ARENA_ALIGN;
  if (remainder != 0)
    size = ((size / SDM_ARENA_ALIGN) + 1) * SDM_ARENA_ALIGN;

  if (arena->used + size > arena->capacity) {
    fprintf(stderr, "ERR: Arena alloc failed\n");
    exit(1);
  }
  void *ret_val = arena->memory + arena->used;
  arena->used += (size == 0) ? SDM_ARENA_ALIGN : size;
  return ret_val;
}

void sdm_arena_destroy(SDM_MemArena *arena) {
  // TODO: If implemented as a linked-list of arenas, destroy them recursively
  arena->capacity = 0;
  free(arena->memory);
}

#endif // SDM_STDLIB_IMPLEMENTATION
