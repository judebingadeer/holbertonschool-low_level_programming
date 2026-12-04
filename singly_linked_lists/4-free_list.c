#include "lists.h"
#include <stdlib.h>

/**
 * free_list - Frees all nodes of a singly linked list
 * @head: Pointer to the first node of the list
 */
void free_list(list_t *head)
{
	list_t *next;

	while (head != NULL)
	{
		next = head->next;
		free(head->str);
		free(head);
		head = next;
	}
}
