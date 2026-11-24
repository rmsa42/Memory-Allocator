#pragma once

#include <sys/mman.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <valgrind/valgrind.h>
#include <valgrind/memcheck.h>

#include <stdlib.h>

typedef struct Chunk {
	size_t size;
	struct Chunk *next;
	struct Chunk *prev;
	bool alloc;
} Chunk;

typedef struct Alloc {
	void *tiny_pool;
	Chunk *free_list;
	bool init;
} Alloc;

static Alloc alloc;
static size_t alloc_count = 1;

#define PTR_ALLOC(ptr) ((Chunk *)(ptr) - 1)->alloc
#define PTR_SIZE(ptr) ((Chunk *)(ptr) - 1)->size - sizeof(Chunk)

void *ft_malloc(size_t size);
void ft_free(void *ptr);

