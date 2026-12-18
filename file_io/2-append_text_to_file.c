#include <fcntl.h>
#include <unistd.h>
#include "main.h"

/**
 * append_text_to_file - Appends text to an existing file
 * @filename: Name of the file
 * @text_content: Text to append
 *
 * Return: 1 on success, or -1 on failure
 */
int append_text_to_file(const char *filename, char *text_content)
{
	int fd;
	size_t len = 0, total = 0;
	ssize_t written;

	if (filename == NULL)
		return (-1);

	fd = open(filename, O_WRONLY | O_APPEND);
	if (fd == -1)
		return (-1);

	if (text_content != NULL)
	{
		while (text_content[len] != '\0')
			len++;

		while (total < len)
		{
			written = write(fd, text_content + total, len - total);
			if (written <= 0)
			{
				close(fd);
				return (-1);
			}
			total += written;
		}
	}

	if (close(fd) == -1)
		return (-1);

	return (1);
}
