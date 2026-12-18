#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

/**
 * file_error - Displays a file error and exits
 * @name: Name of the file
 * @code: Exit status
 */
void file_error(char *name, int code)
{
	if (code == 98)
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", name);
	else
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", name);

	exit(code);
}

/**
 * close_checked - Closes a file descriptor safely
 * @fd: File descriptor to close
 */
void close_checked(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * copy_contents - Copies data using a 1024-byte buffer
 * @from: Source file descriptor
 * @to: Destination file descriptor
 * @argv: Command-line arguments
 */
void copy_contents(int from, int to, char **argv)
{
	char buffer[1024];
	ssize_t bytes, written, total;

	while ((bytes = read(from, buffer, 1024)) > 0)
	{
		total = 0;
		while (total < bytes)
		{
			written = write(to, buffer + total, bytes - total);
			if (written <= 0)
				file_error(argv[2], 99);
			total += written;
		}
	}

	if (bytes == -1)
		file_error(argv[1], 98);
}

/**
 * main - Copies a file to another file
 * @argc: Argument count
 * @argv: Argument values
 *
 * Return: 0 on success
 */
int main(int argc, char **argv)
{
	int fd_from, fd_to;

	if (argc != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}

	fd_from = open(argv[1], O_RDONLY);
	if (fd_from == -1)
		file_error(argv[1], 98);

	fd_to = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0664);
	if (fd_to == -1)
		file_error(argv[2], 99);

	copy_contents(fd_from, fd_to, argv);
	close_checked(fd_from);
	close_checked(fd_to);

	return (0);
}
