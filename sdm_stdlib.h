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
#define ALIGN 0x20
void *sdm_arena_alloc(SDM_MemArena *arena, size_t size) {
  // TODO: If called on an empty arena, it should call the init
  //       function using a default capacity
  // TODO: Extend to "next" arena if needed

  size_t remainder = size % ALIGN;
  if (remainder != 0)
    size = ((size / ALIGN) + 1) * ALIGN;

  if (arena->used + size > arena->capacity) {
    fprintf(stderr, "ERR: Arena alloc failed\n");
    exit(1);
  }
  void *ret_val = arena->memory + arena->used;
  arena->used += (size == 0) ? ALIGN : size;
  return ret_val;
}

void sdm_arena_destroy(SDM_MemArena *arena) {
  // TODO: If implemented as a linked-list of arenas, destroy them recursively
  arena->capacity = 0;
  free(arena->memory);
}

#endif // SDM_STDLIB_IMPLEMENTATION
