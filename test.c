#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

  // Testing StringView

  //  const char *filename = "exampletext.txt";
  //  char *contents;
  //  size_t sz = read_entire_file(filename, &contents);
  //  SDM_StringView contents_sv = (sdm_StringView){.str = contents, .len = sz};
  //
  //  while (contents_sv.len > 0) {
  //    sdm_SV_trim_left(&contents_sv);
  //    SDM_StringView new_word = sdm_SV_chop_next_word(&contents_sv);
  //    sdm_SV_trim_left(&contents_sv);
  //  }
  //
  // free(contents);
  
  const char *test_string = "   Hello world from SDM stdlib!   ";
  SDM_StringView test_sv = sdm_cstring_to_SV(test_string);

  sdm_SV_trim(&test_sv);
  assert(test_sv.len == 28);
  assert(memcmp(test_sv.str, "Hello world from SDM stdlib!", test_sv.len) == 0);
  printf("Trimming tests passed!\n");

  SDM_StringView word = sdm_SV_chop_next_word(&test_sv);
  char *word_cstr = sdm_SV_to_cstring(word);
  assert(strcmp(word_cstr, "Hello") == 0);
  
  while (word.len > 0) {
    printf("Word = \"%.*s\"\n", (int)word.len, word.str);
    sdm_SV_trim_left(&test_sv);
    word = sdm_SV_chop_next_word(&test_sv);
  }

  SDM_HashMap hm = {0};
  sdm_hashmap_init(&hm, 1024, int32_t);

  char *keys[] = {"enthusiastic", "idiot"};
  int values[] = {42, 1337};
  size_t num_keys = sizeof(keys) / sizeof(keys[0]);

  for (size_t i = 0; i < num_keys; i++) {
      sdm_hashmap_put(&hm, sdm_cstring_to_SV(keys[i]), (void*)&values[i]);
  }

  int my_value = *(int *)sdm_hashmap_get(&hm, sdm_cstring_to_SV(keys[0]));
  if (my_value == values[0]) {
      printf("Recovered data from HM successfully!\n");
  } else {
      printf("Data recovery from HM FAILED!\n");
  }

  my_value = sdm_hashmap_geti(&hm, sdm_cstring_to_SV("nonsense"));
  if (my_value < 0)
    printf("Successfully could not find non existing key!\n");
  else printf("Erroneously found non existing key!\n");

  sdm_hashmap_destroy(&hm);
    
  return 0;
}
