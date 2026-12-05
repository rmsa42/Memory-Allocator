NAME = alloc

CC = gcc
CFLAGS = -Wall -Wextra

OBJS = ft_malloc.o main.o

$(NAME): $(OBJS)
	$(CC) -o $(NAME) $^

%.o: %.c
	$(CC) -o $@ $(CFLAGS) -c $<
