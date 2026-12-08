#include <stdlib.h>
#include <string.h>
#include "session.h"

session_t *session_create(const char *id, unsigned int uid,
                          const unsigned char *data, size_t data_len)
{
        session_t *s;
        size_t n;

        if (!id || (data_len && !data))
                return NULL;

        s = malloc(sizeof(*s));
        if (!s)
                return NULL;

        s->id = NULL;
        s->data = NULL;
        s->data_len = 0;
        s->uid = uid;

        n = strlen(id) + 1;
        s->id = malloc(n);
        if (!s->id) {
                free(s);
                return NULL;
        }
        memcpy(s->id, id, n);

        if (data_len) {
                s->data = malloc(data_len);
                if (!s->data) {
                        free(s->id);
                        free(s);
                        return NULL;
                }
                memcpy(s->data, data, data_len);
                s->data_len = data_len;
        }

        return s;
}

int session_set_data(session_t *s, const unsigned char *data,
                     size_t data_len)
{
        unsigned char *tmp;
        unsigned char *copy;

        if (!s)
                return 0;

        if (!data_len) {
                free(s->data);
                s->data = NULL;
                s->data_len = 0;
                return 1;
        }

        if (!data)
                return 0;

        copy = malloc(data_len);
        if (!copy)
                return 0;

        memcpy(copy, data, data_len);
        tmp = realloc(s->data, data_len);
        if (!tmp) {
                free(copy);
                return 0;
        }

        s->data = tmp;
        memcpy(s->data, copy, data_len);
        s->data_len = data_len;
        free(copy);
        return 1;
}

void session_destroy(session_t *s)
{
        if (!s)
                return;

        free(s->id);
        free(s->data);
        free(s);
}
