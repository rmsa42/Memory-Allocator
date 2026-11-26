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

typedef struct Header {
	size_t size;
	bool alloc;
} Header;

typedef struct Free_node {
	struct Free_node *next;
	struct Free_node *prev;
} Free_node;

typedef struct Alloc {
	void *tiny_pool;
	Free_node *free_list;
	bool init;
} Alloc;

static Alloc alloc;

#define PTR_ALLOC(ptr) ((Header *)(ptr) - 1)->alloc
#define PTR_SIZE(ptr) ((Header *)(ptr) - 1)->size

#define pop_node(free_node)														\
		if (free_node->next != NULL) free_node->next->prev = free_node->prev;	\
		if (free_node->prev != NULL) free_node->prev->next = free_node->next;	\

#define push_front(free_node)				\
	(free_node)->next = alloc.free_list;	\
	(free_node)->prev = NULL;				\
	alloc.free_list->prev = (free_node);	\
	alloc.free_list = (free_node);			\

void *ft_malloc(size_t size);
void ft_free(void *ptr);

