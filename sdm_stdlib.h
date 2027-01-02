#ifndef _SDM_STDLIB_H_
#define _SDM_STDLIB_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unistd.h>

size_t read_entire_file(const char *filename, char **contents);

// MemArena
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

// StringView
typedef struct SDM_StringView {
  const char *str;
  size_t len;
} SDM_StringView;

// TODO: Do sdm_StringViews need "peek" functionality?
char sdm_SV_chop_char(SDM_StringView *sv);
void sdm_SV_trim_left(SDM_StringView *sv);
void sdm_SV_trim_right(SDM_StringView *sv);
void sdm_SV_trim(SDM_StringView *sv);
SDM_StringView sdm_SV_chop_by_predicate(SDM_StringView *sv, bool (*func)(char c));
SDM_StringView sdm_SV_chop_next_word(SDM_StringView *sv);
SDM_StringView sdm_cstring_to_SV(const char *cstr);
char *sdm_SV_to_cstring(SDM_StringView sv);

// Hashmap
typedef struct SDM_Hash_Entry {
  SDM_StringView key;
  void *value;
} SDM_Hash_Entry;

typedef struct SDM_HashMap {
  SDM_Hash_Entry *entries;
  size_t count;
  size_t capacity;
  size_t _value_size;
  void *_data;
} SDM_HashMap;

#define sdm_hashmap_init(hm, capacity, value_type)                             \
  _sdm_hashmap_init((hm), (capacity), sizeof(value_type))
void _sdm_hashmap_init(SDM_HashMap *hm, size_t capacity, size_t value_size);
void *sdm_hashmap_get(SDM_HashMap *hm, SDM_StringView key);
int sdm_hashmap_geti(SDM_HashMap *hm, SDM_StringView key);
SDM_Hash_Entry *sdm_hashmap_put(SDM_HashMap *hm, SDM_StringView key, void *value);
void sdm_hashmap_destroy(SDM_HashMap *hm);

#endif /* _SDM_STDLIB_H_ */

#ifdef SDM_STDLIB_IMPLEMENTATION

// TODO: This is the start of a temp buffer implementation
// It needs more thought, and more functionality.
// For example: bookmarking and rewinding
#define SDM_TEMP_BUFFER_CAP (1*1024*1024)
static char _sdm_temp_buffer[SDM_TEMP_BUFFER_CAP];
size_t _sdm_temp_buffer_ptr = 0;

// TODO: Should this allocate into a temp buffer/arena?
// TODO: This should have the sdm_ prefix
// TODO: Error checking on open, fstat, mmap, empty files
size_t read_entire_file(const char *filename, char **contents) {
  int fd = open(filename, O_RDONLY);
  struct stat st;
  int ret = fstat(fd, &st);
  assert(ret==0);
  size_t sz = st.st_size;

  char *mapped = (char*)mmap(NULL, sz, PROT_READ, MAP_PRIVATE, fd, 0);
  close(fd);

  *contents = (char*)calloc(sz + 1, sizeof(char));
  assert(*contents != NULL);

  memcpy(*contents, mapped, sz);
  munmap(mapped, sz);

  return sz;
}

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
  // TODO: Make sure "arena" is not a NULL pointer
  // TODO: Make sure "arena->next" is not a NULL pointer
  if (arena->next->memory != NULL) {
    sdm_arena_destroy(arena->next);
  }
  assert(arena->next != NULL);
  free(arena->next);
  arena->capacity = 0;
  free(arena->memory);
}

// SDM_StringView implementations

char sdm_SV_chop_char(SDM_StringView *sv) {
  assert(sv->len > 0);
  char ret = sv->str[0];
  sv->len -= 1;
  sv->str += 1;
  return ret;
}

void sdm_SV_trim_left(SDM_StringView *sv) {
  while (sv->len > 0 && isspace(sv->str[0]))
    sdm_SV_chop_char(sv);
}

void sdm_SV_trim_right(SDM_StringView *sv) {
  while (sv->len > 0 && isspace(sv->str[sv->len - 1]))
      sv->len -= 1;
}

void sdm_SV_trim(SDM_StringView *sv) {
  sdm_SV_trim_left(sv);
  sdm_SV_trim_right(sv);
}

SDM_StringView sdm_SV_chop_by_predicate(SDM_StringView *sv, bool (*func)(char c)) {
  SDM_StringView ret = {.str = sv->str, .len = 0};

  while (sv->len > 0 && func(sv->str[0])) {
    ret.len += 1;
    sdm_SV_chop_char(sv);
  }

  return ret;
}

bool not_whitespace(char c) {
  return !isspace(c);
}

SDM_StringView sdm_SV_chop_next_word(SDM_StringView *sv) {
  return sdm_SV_chop_by_predicate(sv, not_whitespace);
}

SDM_StringView sdm_cstring_to_SV(const char *cstr) {
  return (SDM_StringView){.str = cstr, .len = strlen(cstr)};
}

char *sdm_SV_to_cstring(SDM_StringView sv) {
  char *cstr = _sdm_temp_buffer + _sdm_temp_buffer_ptr;
  _sdm_temp_buffer_ptr += sv.len + 1;
  assert(_sdm_temp_buffer_ptr < SDM_TEMP_BUFFER_CAP);
  assert(cstr != NULL);
  memcpy(cstr, sv.str, sv.len);
  // TODO: Add null-termination to end of strings
  return cstr;
}

// Hashmap
void _sdm_hashmap_init(SDM_HashMap *hm, size_t capacity, size_t value_size) {
  hm->count = 0;
  hm->capacity = capacity;
  hm->_value_size = value_size;

  hm->entries = calloc(capacity, sizeof(SDM_Hash_Entry));
  if (hm->entries == NULL) {
      fprintf(stderr, "ERR: Memory error.\n");
      exit(1);
  }

  hm->_data = calloc(capacity, value_size);
  if (hm->_data == NULL) {
      fprintf(stderr, "ERR: Memory error.\n");
      exit(1);
  }
}

static size_t sv_hash(SDM_StringView sv) {
  // TODO: This hash produces identical results for anagrams. Is that bad?
  // Maybe "hash_val += hash_val * 33 + (size_t)sv.str[i]" ?
  // But the anagram property makes this useful for testing collisions...
  size_t hash_val = 17;  // TODO: djb2 uses 5381
  for (size_t i = 0; i < sv.len; i++)
    hash_val += (size_t)sv.str[i] * 33;
  return hash_val;
}

static bool sv_compare(SDM_StringView sv1, SDM_StringView sv2) {
  if (sv1.len != sv2.len)
    return false;
  for (size_t i = 0; i < sv1.len; i++) {
      if (sv1.str[i] != sv2.str[i]) return false;
  }
  return true;
}

void *sdm_hashmap_get(SDM_HashMap *hm, SDM_StringView key) {
  int index = sdm_hashmap_geti(hm, key);
  if (index < 0)
    return NULL;
  return hm->entries[index].value;
}

int sdm_hashmap_geti(SDM_HashMap *hm, SDM_StringView key) {
  size_t hash = sv_hash(key) % hm->capacity;

  size_t count = 0;
  while (!sv_compare(hm->entries[hash].key, key)) {
    if (hm->entries[hash].key.len == 0)
      return -1;
    hash = (hash + 1) % hm->capacity;
    count += 1;
    if (count == hm->capacity) return -1;
  }

  return hash;
}

// TODO: Major bug! This function does not look for collisions!
SDM_Hash_Entry *sdm_hashmap_put(
    SDM_HashMap *hm,
    SDM_StringView key,
    void *value) {
  if (hm->count == hm->capacity) {
    fprintf(stderr, "ERR: Hashmap full\n");
    exit(1);
  }
  size_t hash = sv_hash(key) % hm->capacity;
  int index = sdm_hashmap_geti(hm, key);
  if (index < 0)
    index = hash;
  void *data_dest = hm->_data + (index * hm->_value_size);
  memcpy(data_dest, value, hm->_value_size);

  SDM_Hash_Entry entry = {.key = key, .value = data_dest};
  hm->entries[index] = entry;

  hm->count += 1;
  
  return &hm->entries[index];
}

void sdm_hashmap_destroy(SDM_HashMap *hm) {
  free(hm->entries);
  free(hm->_data);
}

#endif // SDM_STDLIB_IMPLEMENTATION
