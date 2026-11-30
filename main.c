#include "ft_malloc.h"
#include <stdlib.h>
#include <unistd.h>

int mult(int x) { return (10 * x); }
int mult2(int x) { return (x * 20); }

void print_array(int *arr, size_t size, int (*cb)(int)) {
	for (size_t i = 0; i < size; i++) {
		arr[i] = cb(i);
		printf("Array %d\n", arr[i]);
	}
}

void alloc_and_free() {
	printf("Alloc and Free\n");
	int *arr = NULL;
	size_t isize = 3;
	size_t ssize = 10;

	arr = ft_malloc(sizeof(int) * isize);
	print_array(arr, isize, mult);
	ft_free(arr);

	char *str1 = ft_malloc(sizeof(char) * ssize);
	char *str2 = ft_malloc(sizeof(char) * ssize);
	char *str3 = ft_malloc(sizeof(char) * ssize);

	ft_free(str1);
	ft_free(str2);
	ft_free(str3);
	printf("\n");
}

// This test doesn't make much sense, because the freed memory goes to the back of the free list
void overwrite_data() {
	printf("Overwrite Data\n");
	size_t arr_size = 10;
	int *arr = ft_malloc(sizeof(int) * arr_size);
	int *arr2 = ft_malloc(sizeof(int) * arr_size);

	printf("Arr Size: %zu\n", GET_CHUNK_SIZE(arr));
	printf("Arr2 Size: %zu\n", GET_CHUNK_SIZE(arr2));
	print_array(arr, arr_size, mult);
	print_array(arr2, arr_size, mult2);

	ft_free(arr);

	// Malloc State: [arr Header][][][][][][][][][][] [arr2 Header][][]...
	// Arr was freed, so next alloc will use that space.
	// ft_malloc needs to ensure there's enough space for the new alloc.
	size_t over_size = arr_size + 1;
	int *overwrite = ft_malloc(sizeof(int) * over_size);

	print_array(overwrite, over_size, mult);
	printf("Arr2 Header: %zu\n", GET_CHUNK_SIZE(arr2));
	ft_free(overwrite);
	printf("\n");
}

void use_all_mem(size_t count) {
	printf("Use_all_Mem\n");
	for (size_t i = 0; i < count; i++) {
		char *ptr = ft_malloc(sizeof(char) * 990);
		if (i % 2) {
			ft_free(ptr);
		}
		printf("\n");
		//ft_free(ptr);
	}
	printf("\n");
}

void empty_free_list() {
	char *arr = ft_malloc(sizeof(char) * 4060);
	ft_free(arr);
}

void test_coalesce() {
	size_t nbr_ptrs = 3;
	char *ptrs[nbr_ptrs];

	// Fragment malloc memory into 3 chunks of 1312 bytes
	for (size_t i = 0; i < nbr_ptrs; i++) {
		ptrs[i] = ft_malloc(sizeof(char) * 1300);
	}
	ft_free(ptrs[0]);
	ft_free(ptrs[2]);
	ft_free(ptrs[1]);

	// Now try to alloc more than 1312 bytes, it must alloc
	// Malloc should coalesce the memory into bigger chunks
	char *ptr = ft_malloc(sizeof(char) * 1400);
	//ft_free(ptr);
}

int main() {
	//alloc_and_free();
	//overwrite_data();
	//use_all_mem(15);
	//empty_free_list();
	test_coalesce();
	//char *ptr = ft_malloc(sizeof(char) * 10);
	//ft_free(ptr);
	//ptr = ft_malloc(sizeof(char) * 10);
	//ft_free(ptr);

	assert(munmap(alloc.tiny_pool, getpagesize()) != -1);
	return (0);
}

