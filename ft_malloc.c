#include "ft_malloc.h"

static void print_free_list() {
	Free_node *tmp = alloc.free_list;

	while (tmp != NULL) {
		Header *h = (Header *)tmp - 1;
		printf("[%p, %zu]", h, h->size);
		tmp = tmp->next;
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

static void *init_pool(size_t size) {
	void *pool = mmap(NULL, size, PROT_WRITE | PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	assert(pool != NULL);
	Header *h = pool;
	h->size = size - sizeof(Header);
	h->alloc = false;
	return (pool);
}

static void *find_chunk(size_t size) {
	Free_node *free_list = alloc.free_list;
	Header *h = (Header *)free_list - 1;

	while (free_list != NULL && h->size < size) {
		free_list = free_list->next;
		h = (Header *)free_list - 1;
	}
	if (free_list == NULL) {
		printf("Need more memory\n");
		exit(1);
	}

	printf("Chunk %p\n", h);
	return (h);
}

static void split_chunk(Free_node *alloced_chunk, Header *footer, size_t size) {
	Header *split_h = footer + 1;
	Free_node *split_chunk = (Free_node *)(split_h + 1);

	split_h->size = footer->size - size - sizeof(Header) * 2;
	split_h->alloc = false;
	split_chunk->next = alloced_chunk->next;
	split_chunk->prev = alloced_chunk->prev;
	if (alloced_chunk == alloc.free_list) {
		printf("New Header %p %zu\n", split_h, split_h->size);
		alloc.free_list = split_chunk;
		printf("New free list head %p\n", alloc.free_list);
	} else {
		if (split_chunk->next != NULL) split_chunk->next->prev = split_chunk;
		if (split_chunk->prev != NULL) split_chunk->prev->next = split_chunk;
	}
}

void *ft_malloc(size_t size) {
	if (!alloc.init) {
		alloc.init = true;
		alloc.tiny_pool = init_pool(getpagesize());
		alloc.free_list = (Free_node *)((Header *)alloc.tiny_pool + 1);
		alloc.free_list->next = NULL;
		alloc.free_list->prev = NULL;
		printf("MMap %p FreeList %p\n", alloc.tiny_pool, alloc.free_list);
	}
	size_t aligned_size = size_class(size);
	Header *chunk = find_chunk(aligned_size);
	Header *footer = (Header *)((char *)(chunk + 1) + aligned_size);
	footer->size = chunk->size; // Just to work in split_chunk
	printf("Aligned footer %p %zu\n", footer, footer->size);

	if (chunk->size > aligned_size) {
		split_chunk((Free_node *)(chunk + 1), footer, aligned_size);
	} else if (chunk->size == aligned_size) {
		Free_node *free_node = (Free_node *)chunk + 1;
		if (free_node == alloc.free_list) {
			alloc.free_list = free_node->next;
		} else {
			pop_node(free_node);
		}
	}
	chunk->size = aligned_size;
	chunk->alloc = true;
	footer->size = aligned_size;
	footer->alloc = true;
	printf("Alloc %p - %p %zu, Total %zu bytes\n", chunk + 1, (char *)(chunk + 1) + chunk->size, chunk->size, sizeof(Header) * 2 + chunk->size);

	void *ptr = (void *)(chunk + 1);
	return (ptr);
}

void ft_free(void *ptr) {
	if (ptr == NULL) {
		return;
	}
	Header *h = (Header *)ptr - 1;
	Header *f = (Header *)((char *)ptr + h->size);
	printf("Free Header %p %zu\n", h, h->size);
	printf("Free Footer %p %zu\n", f, f->size);
	Header *next_chunk = f + 1;
	Header *prev_chunk = h - 1;
	printf("Next %p %zu %d\n", next_chunk, next_chunk->size, next_chunk->alloc);
	printf("Prev %p %zu %d\n", prev_chunk, prev_chunk->size, next_chunk->alloc);
	push_front((Free_node *)ptr);
	print_free_list();
}

