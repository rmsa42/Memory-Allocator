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

typedef struct Chunk_Data {
	size_t size;
	bool alloc;
} Chunk_Data;

typedef struct Free_Node {
	struct Free_Node *next;
	struct Free_Node *prev;
} Free_Node;

typedef struct Alloc {
	void *tiny_pool;
	Free_Node *free_list;
	bool init;
} Alloc;

static Alloc alloc;

#define GET_CHUNK_SIZE(ptr) ((Chunk_Data *)(ptr) - 1)->size
#define GET_CHUNK_HEADER(ptr) (Chunk_Data *)(ptr) - 1
#define GET_CHUNK_FOOTER(ptr) (Chunk_Data *)((char *)ptr + (GET_CHUNK_HEADER(ptr))->size)
#define GET_FREE_NODE_METADATA(header) (Free_Node *)((header) + 1)

#define align16size(size) ((size) + 15) & ~15

#define copy_node(cpy_node, free_node)	\
	free_node->next = cpy_node->next;	\
	free_node->prev = cpy_node->prev;	\

#define pop_node(head, free_node)													\
	if ((free_node) == head) {														\
		head = (free_node)->next;													\
	} else {																		\
		if ((free_node)->next != NULL) (free_node)->next->prev = (free_node)->prev;	\
		if ((free_node)->prev != NULL) (free_node)->prev->next = (free_node)->next;	\
	}																				\

#define push_front(free_node)					\
	(free_node)->next = alloc.free_list;		\
	(free_node)->prev = NULL;					\
	if (alloc.free_list != NULL) {				\
		alloc.free_list->prev = (free_node);	\
	}											\
	alloc.free_list = (free_node);				\

void *ft_malloc(size_t size);
void ft_free(void *ptr);
void show_mem_alloc();

