#include "ft_malloc.h"

void show_mem_alloc() {
	char *pool = (char *)alloc.tiny_pool;
	size_t offset = 0;

	printf("Pool : %p\n", pool);
	while (offset < 4096) {
		Chunk_Data *chunk_h = (Chunk_Data *)(pool + offset);
		if (chunk_h->alloc == true) {
			printf("\t%p - %p : %zu bytes\n", chunk_h + 1, (char *)(chunk_h + 1) + chunk_h->size, chunk_h->size);
		}
		if (chunk_h->size == 0) offset += 16;
		else offset += chunk_h->size + sizeof(Chunk_Data) * 2;
	}
	printf("End\n");
}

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
	assert(pool != MAP_FAILED);
	Chunk_Data *h = pool;
	h->size = size - sizeof(Chunk_Data) * 2;
	h->alloc = false;
	// Perhaps i need to set up the footer as well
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
	// Perhaps i need to set up the remainder footer as well
	chunk_rem_h->size = chunk_h->size - chunk_total_size;
	push_front(chunk_rem_node);
}

void *ft_malloc(size_t size) {
	if (!alloc.init) {
		alloc.init = true;
		alloc.tiny_pool = init_pool(getpagesize());
		alloc.free_list = (Free_Node *)((Chunk_Data *)alloc.tiny_pool + 1);
		printf("MMap %p, %zu bytes\n", alloc.tiny_pool, ((Chunk_Data *)alloc.tiny_pool)->size);
		printf("FreeList %p\n", alloc.free_list);
	}
	size_t asize = align16size(size);
	Chunk_Data *chunk_h = find_chunk(asize);
	Chunk_Data *chunk_f = (Chunk_Data *)((char *)(chunk_h + 1) + asize);

	split_chunk(chunk_h, asize);
	chunk_h->size = asize;
	chunk_h->alloc = true;
	chunk_f->size = asize;
	chunk_f->alloc = true;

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
		Chunk_Data *next_f = (Chunk_Data *)((char *)next_chunk + next_chunk->size + sizeof(Chunk_Data));
		Free_Node *pop = (Free_Node *)(next_chunk + 1);
		//printf("N&P size %zu %zu\n", next_chunk->size, next_chunk->size);
		next_f->size = prev_chunk->size + h->size + next_chunk->size + sizeof(Chunk_Data) * 4;
		prev_h->size = next_f->size;
		pop_node(alloc.free_list, pop);
		printf("Coalesce prev size %zu %p %p\n", prev_h->size, prev_h, next_f);
		return (true);
	} else if (!prev_alloc) {
		Chunk_Data *prev_h = (Chunk_Data *)((char *)prev_chunk - prev_chunk->size - sizeof(Chunk_Data));
		printf("Coalesce Prev %p %p\n", prev_h, f);
		f->size = prev_chunk->size + h->size + sizeof(Chunk_Data) * 2;
		prev_h->size = f->size;
		return (true);
	} else if (!next_alloc) {
		Free_Node *chunk_node = (Free_Node *)(h + 1);
		Free_Node *next_node = (Free_Node *)(next_chunk + 1);
		Chunk_Data *next_f = (Chunk_Data *)((char *)next_chunk + next_chunk->size + sizeof(Chunk_Data));
		printf("Coalesce Next %p %p\n", h, next_f);
		pop_node(alloc.free_list, next_node);
		h->size += next_chunk->size + sizeof(Chunk_Data) * 2;
		next_f->size = h->size;
		push_front(chunk_node);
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

