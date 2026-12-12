#include <stdlib.h>
#include <string.h>
#include "session.h"

/**
 * session_create - Create a new session with owned memory
 * @id: Session identifier
 * @uid: User identifier
 * @data: Session data
 * @data_len: Length of session data
 *
 * Return: Pointer to the session, or NULL on failure
 */
session_t *session_create(const char *id, unsigned int uid,
			 const unsigned char *data, size_t data_len)
{
	session_t *s;
	size_t id_len;

	if (id == NULL || (data_len > 0 && data == NULL))
		return (NULL);

	s = malloc(sizeof(*s));
	if (s == NULL)
		return (NULL);

	s->id = NULL;
	s->data = NULL;
	s->data_len = 0;
	s->uid = uid;

	id_len = strlen(id);
	s->id = malloc(id_len + 1);
	if (s->id == NULL)
		goto fail;

	memcpy(s->id, id, id_len + 1);

	if (data_len > 0)
	{
		s->data = malloc(data_len);
		if (s->data == NULL)
			goto fail;

		memcpy(s->data, data, data_len);
		s->data_len = data_len;
	}

	return (s);

fail:
	free(s->data);
	free(s->id);
	free(s);
	return (NULL);
}

/**
 * session_set_data - Update session data safely
 * @s: Session pointer
 * @data: New session data
 * @data_len: Length of new data
 *
 * Return: 1 on success, 0 on failure
 */
int session_set_data(session_t *s, const unsigned char *data, size_t data_len)
{
	unsigned char *tmp;

	if (s == NULL)
		return (0);

	if (data_len == 0)
	{
		free(s->data);
		s->data = NULL;
		s->data_len = 0;
		return (1);
	}

	if (data == NULL)
		return (0);

	tmp = malloc(data_len);
	if (tmp == NULL)
		return (0);

	memcpy(tmp, data, data_len);

	free(s->data);
	s->data = tmp;
	s->data_len = data_len;

	return (1);
}

/**
 * session_destroy - Free all memory owned by a session
 * @s: Session to destroy
 */
void session_destroy(session_t *s)
{
	if (s == NULL)
		return;

	free(s->id);
	free(s->data);
	free(s);
}
