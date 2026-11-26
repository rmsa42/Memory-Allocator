#include "ft_malloc.h"
#include <stdlib.h>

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

	printf("Arr Size: %zu\n", PTR_SIZE(arr));
	printf("Arr2 Size: %zu\n", PTR_SIZE(arr2));
	print_array(arr, arr_size, mult);
	print_array(arr2, arr_size, mult2);

	ft_free(arr);

	// Malloc State: [arr Header][][][][][][][][][][] [arr2 Header][][]...
	// Arr was freed, so next alloc will use that space.
	// ft_malloc needs to ensure there's enough space for the new alloc.
	size_t over_size = arr_size + 1;
	int *overwrite = ft_malloc(sizeof(int) * over_size);

	print_array(overwrite, over_size, mult);
	printf("Arr2 Header: %zu\n", PTR_SIZE(arr2));
	ft_free(overwrite);
	printf("\n");
}

void use_all_mem(size_t count) {
	printf("Use_all_Mem\n");
	for (size_t i = 0; i < count; i++) {
		char *ptr = ft_malloc(sizeof(char) * 300);
		if (i % 2) {
			ft_free(ptr);
		}
		printf("\n");
		//ft_free(ptr);
	}
	printf("\n");
}

int main() {
	alloc_and_free();
	overwrite_data();
	//use_all_mem(15);
	char *ptr = ft_malloc(10);
	for (int i = 0; i < 10; i++) {
		ptr[i] = 'a';
	}
	ptr[9] = '\0';
	printf("String %s\n", ptr);
	ft_free(ptr);
	char *ptr2 = ft_malloc(100);

	assert(munmap(alloc.tiny_pool, getpagesize()) != -1);
	return (0);
}

