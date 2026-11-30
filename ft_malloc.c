#include "ft_malloc.h"

static void print_free_list() {
	Free_Node *tmp = alloc.free_list;

	while (tmp != NULL) {
		Chunk_Data *h = (Chunk_Data *)tmp - 1;
		printf("[%p, %zu]", h, h->size);
		tmp = tmp->next;
	}
	printf("\n");
}

static void *init_pool(size_t size) {
	void *pool = mmap(NULL, size, PROT_WRITE | PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
	assert(pool != NULL);
	Chunk_Data *h = pool;
	h->size = size - sizeof(Chunk_Data) * 2;
	h->alloc = false;
	return (pool);
}

static void *find_chunk(size_t size) {
	Free_Node *free_list = alloc.free_list;
	Chunk_Data *h = (Chunk_Data *)free_list - 1;

	while (free_list != NULL && h->size < size) {
		free_list = free_list->next;
		h = (Chunk_Data *)free_list - 1;
	}
	if (free_list == NULL) {
		printf("Need more memory\n");
		exit(1);
	}

	printf("Chunk %p\n", h);
	return (h);
}

static void split_chunk(Free_Node *alloced_chunk, Chunk_Data *footer, size_t size) {
	Chunk_Data *split_h = footer + 1;
	Free_Node *split_chunk = (Free_Node *)(split_h + 1);

	split_h->size = footer->size - size - sizeof(Chunk_Data) * 2;
	split_h->alloc = false;
	split_chunk->next = alloced_chunk->next;
	split_chunk->prev = alloced_chunk->prev;
	if (alloced_chunk == alloc.free_list) {
		printf("New Chunk_Data %p %zu\n", split_h, split_h->size);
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
		alloc.free_list = (Free_Node *)((Chunk_Data *)alloc.tiny_pool + 1);
		alloc.free_list->next = NULL;
		alloc.free_list->prev = NULL;
		printf("MMap %p FreeList %p\n", alloc.tiny_pool, alloc.free_list);
	}
	size_t aligned_size = align16size(size);
	Chunk_Data *chunk = find_chunk(aligned_size);
	Chunk_Data *footer = (Chunk_Data *)((char *)(chunk + 1) + aligned_size);
	footer->size = chunk->size; // Just to work in split_chunk
	printf("Footer %p %zu\n", footer, footer->size);

	if (chunk->size > aligned_size) {
		split_chunk((Free_Node *)(chunk + 1), footer, aligned_size);
	} else if (chunk->size == aligned_size) {
		Free_Node *free_node = (Free_Node *)chunk + 1;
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
	printf("Alloc %p - %p %zu, Total %zu bytes\n", chunk + 1, (char *)(chunk + 1) + chunk->size, chunk->size, sizeof(Chunk_Data) * 2 + chunk->size);

	return ((void *)(chunk + 1));
}

// Need to clean this function
// - I need to reallocate the footer whenever a chunk is coalesce
static bool coalesce(Chunk_Data *h, Chunk_Data *f) {
	Chunk_Data *next_chunk = f + 1; // Header of next chunk
	Chunk_Data *prev_chunk = h - 1; // Footer of previous chunk
	bool prev_alloc = (void *)prev_chunk >= (void *)alloc.tiny_pool ? prev_chunk->alloc : true;
	bool next_alloc = (void *)next_chunk < (void *)alloc.tiny_pool + getpagesize() ? next_chunk->alloc : true;

	printf("N&P %p %p\n", next_chunk, prev_chunk);
	if (!prev_alloc && !next_alloc) {
		Chunk_Data *prev_h = (Chunk_Data *)((char *)prev_chunk - prev_chunk->size - sizeof(Chunk_Data));
		Free_Node *pop = (Free_Node *)(next_chunk + 1);

		printf("N&P size %zu %zu\n", next_chunk->size, next_chunk->size);
		prev_chunk->size += h->size + next_chunk->size + sizeof(Chunk_Data) * 4;
		prev_h->size = prev_chunk->size;
		if (pop == alloc.free_list) {
			alloc.free_list = pop->next;
		} else {
			pop_node(pop);
		}
		printf("Coalesce prev size %zu\n", prev_h->size);
		return (true);
	} else if (!prev_alloc) {
		Chunk_Data *prev_h = (Chunk_Data *)((char *)prev_chunk - prev_chunk->size - sizeof(Chunk_Data));
		prev_chunk->size += h->size;
		prev_h->size = prev_chunk->size;
		printf("Coalesce prev size %zu\n", prev_h->size);
		return (true);
	} else if (!next_alloc) {
		Free_Node *chunk_node = (Free_Node *)(h + 1);
		Free_Node *next_node = (Free_Node *)(next_chunk + 1);
		copy_node(next_node, chunk_node);
		if (next_node == alloc.free_list) {
			alloc.free_list = chunk_node;
		} else {
			if (next_node->prev != NULL) next_node->prev->next = chunk_node;
			if (next_node->next != NULL) next_node->next->prev = chunk_node;
		}
		h->size += next_chunk->size;
		f->size = h->size;
		printf("Coalesce next size %zu %zu\n", h->size, f->size);
		return (true);
	}
	return (false);
}

void ft_free(void *ptr) {
	if (ptr == NULL) {
		return;
	}
	Chunk_Data *h = GET_CHUNK_HEADER(ptr);
	Chunk_Data *f = (Chunk_Data *)((char *)ptr + h->size);

	h->alloc = false;
	f->alloc = false;
	if (!coalesce(h, f)) {
		push_front((Free_Node *)ptr);
	}
	print_free_list();
}

