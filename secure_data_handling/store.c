#include <stdlib.h>
#include <string.h>
#include "store.h"

/**
 * store_init - Initialize an empty store
 * @st: Store to initialize
 */
void store_init(store_t *st)
{
	if (st != NULL)
		st->head = NULL;
}

/**
 * node_create - Allocate a node for a session
 * @s: Session to store
 *
 * Return: New node, or NULL on failure
 */
static node_t *node_create(session_t *s)
{
	node_t *n = malloc(sizeof(*n));

	if (n == NULL)
		return (NULL);

	n->sess = s;
	n->next = NULL;

	return (n);
}

/**
 * store_add - Insert a session, taking ownership of it
 * @st: Store
 * @s: Session to insert
 *
 * Return: 1 on success, 0 on failure
 */
int store_add(store_t *st, session_t *s)
{
	node_t *n, *cur;

	if (s == NULL)
		return (0);

	if (st == NULL || s->id == NULL)
	{
		session_destroy(s);
		return (0);
	}

	cur = st->head;

	while (cur != NULL)
	{
		if (cur->sess == s)
			return (0);

		if (cur->sess != NULL && cur->sess->id != NULL &&
		    strcmp(cur->sess->id, s->id) == 0)
		{
			session_destroy(s);
			return (0);
		}

		cur = cur->next;
	}

	n = node_create(s);

	if (n == NULL)
	{
		session_destroy(s);
		return (0);
	}

	n->next = st->head;
	st->head = n;

	return (1);
}

/**
 * store_get - Find a session by its ID
 * @st: Store
 * @id: ID to find
 *
 * Return: Session or NULL
 */
session_t *store_get(store_t *st, const char *id)
{
	node_t *cur;

	if (st == NULL || id == NULL)
		return (NULL);

	cur = st->head;

	while (cur != NULL)
	{
		if (cur->sess != NULL && cur->sess->id != NULL &&
		    strcmp(cur->sess->id, id) == 0)
			return (cur->sess);

		cur = cur->next;
	}

	return (NULL);
}

/**
 * store_delete - Remove a session from the store
 * @st: Store
 * @id: ID to remove
 * @out: Receives ownership of removed session, if not NULL
 *
 * Return: 1 if found, 0 otherwise
 */
int store_delete(store_t *st, const char *id, session_t **out)
{
	node_t *cur, *prev;

	if (out != NULL)
		*out = NULL;

	if (st == NULL || id == NULL)
		return (0);

	prev = NULL;
	cur = st->head;

	while (cur != NULL)
	{
		if (cur->sess != NULL && cur->sess->id != NULL &&
		    strcmp(cur->sess->id, id) == 0)
		{
			if (prev != NULL)
				prev->next = cur->next;
			else
				st->head = cur->next;

			if (out != NULL)
				*out = cur->sess;
			else
				session_destroy(cur->sess);

			free(cur);
			return (1);
		}

		prev = cur;
		cur = cur->next;
	}

	return (0);
}

/**
 * store_destroy - Destroy all sessions and nodes in a store
 * @st: Store
 */
void store_destroy(store_t *st)
{
	node_t *cur, *next;

	if (st == NULL)
		return;

	cur = st->head;
	st->head = NULL;

	while (cur != NULL)
	{
		next = cur->next;
		session_destroy(cur->sess);
		free(cur);
		cur = next;
	}
}
