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
static size_t alloc_count = 0;

#define PTR_ALLOC(ptr) ((Chunk *)(ptr) - 1)->alloc
#define PTR_SIZE(ptr) ((Chunk *)(ptr) - 1)->size - sizeof(Chunk)

static void print_alloc(Chunk *h, size_t size_req) {
	void *ptr_data = h + 1;
	void *ptr_end = (char *)h + h->size;

	printf("Alloc Info %zu\n", alloc_count);
	printf("\tTotal: %p - %p %zu bytes\n", h, ptr_end, h->size);
	printf("\tMetadata: %p - %p %zu bytes\n", h, h + 1, sizeof(Chunk));
	printf("\tPtrData: %p - %p %zu bytes\n", ptr_data, ptr_end, h->size - sizeof(Chunk));
	printf("\tSizeReq: %zu bytes\n", size_req);
}

static void print_free(Chunk *h) {
	Chunk *head = alloc.free_list;

	printf("Free Ptr: %p\n", h);
	printf("\tFree list:");
	while (head != NULL) {
		printf(" [%p, %zu]", head, head->size);
		head = head->next;
	}
	printf("\n");
}

static size_t size_class(size_t size) {
	size_t tiny_class = 16;

	while (size > tiny_class) {
		tiny_class <<= 1;
	}
	return (tiny_class);
}

static void *alignptr(void *ptr, short align) {
	uintptr_t _ptr = 0;
	short mod;

	memcpy(&_ptr, &ptr, sizeof(uintptr_t));
	mod = _ptr % align;
	if (mod == 0) {
		return (ptr);
	}
	_ptr += align - mod;
	memcpy(&ptr, &_ptr, sizeof(uintptr_t));
	return (ptr);
}

static void *ft_malloc(size_t size) {
	if (!alloc.init) {
		alloc.init = true;
		alloc.tiny_pool = mmap(NULL, getpagesize(), PROT_WRITE | PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
		assert(alloc.tiny_pool != NULL);
		alloc.free_list = (Chunk *)alloc.tiny_pool;
		alloc.free_list->size = getpagesize();
		alloc.free_list->alloc = false;
		alloc.free_list->next = NULL;
		printf("Mmap %p %zu\n", alloc.tiny_pool, alloc.free_list->size);
	}
	Chunk *chunk = alloc.free_list;
	size_t alloc_size = size_class(size) + sizeof(Chunk);

	if (chunk->size > alloc_size) {
		alloc.free_list = (Chunk *)((char *)chunk + alloc_size);
		alloc.free_list->size = chunk->size - alloc_size;
		alloc.free_list->alloc = false;
		alloc.free_list->next = chunk->next;
		if (chunk->next != NULL) chunk->next->prev = alloc.free_list;
	} else {
		while (alloc_size > chunk->size) {
			chunk = chunk->next;
		}
		chunk->prev->next = chunk->next;
		chunk->next->prev = chunk->prev;
		//printf("Found this free chunk %p\n", chunk);
		//printf("Prev this free chunk %p\n", chunk->prev);
		//if (alloc_count == 4) exit(1);
	}
	chunk->size = alloc_size;
	chunk->alloc = true;
	chunk->next = NULL;

	// Preparing the ptr to return it to the user
	void *ptr = chunk + 1; // Pass the block header
	ptr = alignptr(ptr, 16); // Align the ptr to 16 bytes

	// Start Debug
	//print_alloc(chunk, size);
	VALGRIND_MALLOCLIKE_BLOCK(ptr, PTR_SIZE(ptr), 0, 0);
	alloc_count++;
	// End Debug

	return (ptr);
}

static void ft_free(void *ptr) {
	Chunk *chunk = (Chunk *)ptr - 1;

	VALGRIND_FREELIKE_BLOCK(ptr, 0);
	chunk->alloc = false;

	Chunk *tmp = alloc.free_list;
	tmp->prev = chunk;
	while (tmp->next != NULL) {
		tmp = tmp->next;
	}
	tmp->next = chunk;
	chunk->prev = tmp;
	//printf("Prev %p\n", chunk->prev);
	//print_free(chunk);
}

