#include "lists.h"

/**
 * sum_dlistint - Calculates the sum of all node values
 * @head: Pointer to the first node of the list
 *
 * Return: Sum of all node values, or 0 if empty
 */
int sum_dlistint(dlistint_t *head)
{
	int sum = 0;

	while (head != NULL)
	{
		sum += head->n;
		head = head->next;
	}

	return (sum);
}
