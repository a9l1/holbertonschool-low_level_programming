
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define BUFFER_SIZE 1024

/**
 * close_fd - closes a file descriptor
 * @fd: file descriptor to close
 */
void close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * copy_content - copies content between two files
 * @fd_from: source file descriptor
 * @fd_to: destination file descriptor
 * @av: program arguments
 */
void copy_content(int fd_from, int fd_to, char **av)
{
	char buffer[BUFFER_SIZE];
	ssize_t bytes_read, bytes_written, total;

	while ((bytes_read = read(fd_from, buffer, BUFFER_SIZE)) > 0)
	{
		total = 0;
		while (total < bytes_read)
		{
			bytes_written = write(fd_to, buffer + total,
					      bytes_read - total);
			if (bytes_written <= 0)
			{
				dprintf(STDERR_FILENO, "Error: Can't write to %s\n",
					av[2]);
				exit(99);
			}
			total += bytes_written;
		}
	}
	if (bytes_read == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n",
			av[1]);
		exit(98);
	}
}

/**
 * main - copies the content of one file to another
 * @ac: number of arguments
 * @av: array of arguments
 *
 * Return: 0 on success
 */
int main(int ac, char **av)
{
	int fd_from, fd_to;

	if (ac != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}
	fd_from = open(av[1], O_RDONLY);
	if (fd_from == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n",
			av[1]);
		exit(98);
	}
	fd_to = open(av[2], O_WRONLY | O_CREAT | O_TRUNC, 0664);
	if (fd_to == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n",
			av[2]);
		exit(99);
	}
	copy_content(fd_from, fd_to, av);
	close_fd(fd_from);
	close_fd(fd_to);
	return (0);
}

