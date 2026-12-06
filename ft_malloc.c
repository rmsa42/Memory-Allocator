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

static void *find_chunk(size_t asize) {
	Free_Node *chunks = alloc.free_list;
	Chunk_Data *chunk_h = (Chunk_Data *)chunks - 1;

	while (chunks != NULL && chunk_h->size < asize) {
		chunks = chunks->next;
		chunk_h = (Chunk_Data *)chunks - 1;
	}
	if (chunks == NULL) {
		printf("Need more memory\n");
		exit(1);
	}

	printf("Chunk %p\n", chunk_h);
	return (chunk_h);
}

// This version does a pop and a push_front of a node. If there's no remainder only makes a pop
static void split_chunk(Chunk_Data *chunk_h, size_t asize) {
	size_t chunk_total_size = asize + sizeof(Chunk_Data) * 2;
	Chunk_Data *chunk_rem_h = (Chunk_Data *)((char *)chunk_h + chunk_total_size);
	Free_Node *chunk_rem_node = (Free_Node *)(chunk_rem_h + 1);
	Free_Node *chunk_node = (Free_Node *)(chunk_h + 1);

	pop_node(alloc.free_list, chunk_node);
	if (chunk_h->size - asize == 0) {
		printf("\tHaha Got it\n");
		return;
	}
	// Create a new node with the remainder size
	chunk_rem_h->size = chunk_h->size - chunk_total_size;
	push_front(chunk_rem_node);
}

void *ft_malloc(size_t size) {
	if (!alloc.init) {
		alloc.init = true;
		alloc.tiny_pool = init_pool(getpagesize());
		alloc.free_list = (Free_Node *)((Chunk_Data *)alloc.tiny_pool + 1);
		printf("MMap %p FreeList %p\n", alloc.tiny_pool, alloc.free_list);
	}
	size_t asize = align16size(size);
	Chunk_Data *chunk_h = find_chunk(asize);
	Chunk_Data *chunk_f = (Chunk_Data *)((char *)(chunk_h + 1) + asize);

	split_chunk(chunk_h, asize);
	chunk_h->size = asize;
	chunk_h->alloc = true;
	chunk_f->size = asize;
	chunk_f->alloc = true;
	printf("Alloc %p - %p %zu, Total %zu bytes\n\n", chunk_h + 1, (char *)(chunk_h + 1) + chunk_h->size, chunk_h->size, sizeof(Chunk_Data) * 2 + chunk_h->size);

	return ((void *)(chunk_h + 1));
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
		pop_node(alloc.free_list, pop);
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

