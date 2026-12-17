#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

/**
 * close_fd - closes a file descriptor
 * @fd: descriptor to close
 *
 * Return: 0 on success, or -1 on failure
 */
int close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		return (-1);
	}
	return (0);
}

/**
 * copy_data - copies data between two file descriptors
 * @fd_from: source file descriptor
 * @fd_to: destination file descriptor
 * @file_from: source file name
 * @file_to: destination file name
 *
 * Return: 0 on success, 98 on read failure, or 99 on write failure
 */
int copy_data(int fd_from, int fd_to, char *file_from, char *file_to)
{
	char buffer[1024];
	ssize_t bytes_read, bytes_written;
	size_t offset;

	while ((bytes_read = read(fd_from, buffer, sizeof(buffer))) > 0)
	{
		offset = 0;
		while (offset < (size_t)bytes_read)
		{
			bytes_written = write(fd_to, buffer + offset,
					      (size_t)bytes_read - offset);
			if (bytes_written <= 0)
			{
				dprintf(STDERR_FILENO,
					"Error: Can't write to %s\n", file_to);
				return (99);
			}
			offset += (size_t)bytes_written;
		}
	}

	if (bytes_read == -1)
	{
		dprintf(STDERR_FILENO,
			"Error: Can't read from file %s\n", file_from);
		return (98);
	}
	return (0);
}

/**
 * main - copies a file to another file
 * @ac: number of arguments
 * @av: arguments
 *
 * Return: 0 on success, or an error code on failure
 */
int main(int ac, char **av)
{
	int fd_from;
	int fd_to;
	int result;
	int close_status;

	if (ac != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		return (97);
	}

	fd_from = open(av[1], O_RDONLY);
	if (fd_from == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", av[1]);
		return (98);
	}

	fd_to = open(av[2], O_WRONLY | O_CREAT | O_TRUNC, 0664);
	if (fd_to == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", av[2]);
		if (close_fd(fd_from) == -1)
			return (100);
		return (99);
	}

	result = copy_data(fd_from, fd_to, av[1], av[2]);
	close_status = close_fd(fd_from);
	if (close_fd(fd_to) == -1)
		close_status = -1;
	if (close_status == -1)
		return (100);

	return (result);
}
