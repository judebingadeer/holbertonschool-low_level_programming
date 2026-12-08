#include "hash_tables.h"
#include <stddef.h>

/**
 * key_index - Gets the index of a key in a hash table
 * @key: Key to hash
 * @size: Size of the hash table array
 *
 * Return: Index of the key
 */
unsigned long int key_index(const unsigned char *key, unsigned long int size)
{
	if (key == NULL || size == 0)
		return (0);

	return (hash_djb2(key) % size);
}
