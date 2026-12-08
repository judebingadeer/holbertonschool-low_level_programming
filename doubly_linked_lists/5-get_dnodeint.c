#include "lists.h"

/**
 * get_dnodeint_at_index - Gets a node at a given index
 * @head: Pointer to the first node
 * @index: Zero-based index of the requested node
 *
 * Return: Pointer to the node, or NULL if not found
 */
dlistint_t *get_dnodeint_at_index(dlistint_t *head, unsigned int index)
{
	unsigned int i = 0;

	while (head != NULL && i < index)
	{
		head = head->next;
		i++;
	}

	return (head);
}
