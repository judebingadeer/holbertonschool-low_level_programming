#include "lists.h"
#include <stdlib.h>

/**
 * free_dlistint - Frees all nodes in a doubly linked list
 * @head: Pointer to the first node of the list
 */
void free_dlistint(dlistint_t *head)
{
	dlistint_t *next;

	while (head != NULL)
	{
		next = head->next;
		free(head);
		head = next;
	}
}
