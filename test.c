#include <stdio.h>
#include <stdlib.h>

#define SDM_STDLIB_IMPLEMENTATION
#include "sdm_stdlib.h"

// TODO: Make this into a proper test suite
// Look into the Unity test thing
int main(void) {
  SDM_MemArena arena = {0};
  
  char *ap1 = sdm_arena_alloc(&arena, 0);
  char *ap2 = sdm_arena_alloc(&arena, 0);
  char *ap3 = sdm_arena_alloc(&arena, 0);
  
  printf("ap1 = %p\n", ap1);
  printf("ap2 = %p\n", ap2);
  printf("ap3 = %p\n", ap3);
  
  sdm_arena_destroy(&arena);

  SDM_MemArena small_arena = {0};
  sdm_arena_init(&small_arena, 0x20);

  char *small_ptr1 = sdm_arena_alloc(&small_arena, 0x10);
  char *small_ptr2 = sdm_arena_alloc(&small_arena, 0x100);
  char *small_ptr3 = sdm_arena_alloc(&small_arena, 0x10);

  *small_ptr1 = 'a';
  *small_ptr2 = 'b';
  *small_ptr3 = 'c';

  printf("small_ptr1 = %p (%c)\n", small_ptr1, *small_ptr1);
  printf("small_ptr2 = %p (%c)\n", small_ptr2, *small_ptr2);
  printf("small_ptr3 = %p (%c)\n", small_ptr3, *small_ptr3);

  sdm_arena_destroy(&small_arena);

  return 0;
}
