#include "hash_tables.h"
#include <stdio.h>

/**
 * hash_table_print - Prints a hash table in array and list order
 * @ht: Pointer to the hash table
 */
void hash_table_print(const hash_table_t *ht)
{
	unsigned long int i;
	hash_node_t *node;
	int first = 1;

	if (ht == NULL)
		return;

	printf("{");
	for (i = 0; i < ht->size; i++)
	{
		node = ht->array[i];
		while (node != NULL)
		{
			if (!first)
				printf(", ");
			printf("%c%s%c: %c%s%c", 39, node->key, 39,
			       39, node->value, 39);
			first = 0;
			node = node->next;
		}
	}
	printf("}\n");
}
