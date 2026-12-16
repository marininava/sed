#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "operations.h"



int delete_line(const char *line, const char *text)
{
    if (text[0] == '\0')
    {
        return 0;
    }

    if (strstr(line, text) != NULL)
    {
        return 1;
    }

    return 0;
}



char *replace_text(const char *line, const char *old_text, const char *new_text)
{
    if (old_text[0] == '\0')
    {
        return NULL;
    }

    size_t old_len = strlen(old_text);
    size_t new_len = strlen(new_text);
    size_t line_len = strlen(line);
    size_t count = 0;

    const char *pos = line;

    while ((pos = strstr(pos, old_text)) != NULL)
    {
        count++;
        pos += old_len;
    }

    size_t result_len;

    if (new_len >= old_len)
    {
        size_t difference = new_len - old_len;

       if (difference != 0 && count > (SIZE_MAX - line_len - 1) / difference)
       {
        return NULL;
       }
       
       result_len = line_len + count * difference;
    }
    else
    {
        result_len = line_len - count * (old_len - new_len);
    }

    char *result = malloc(result_len + 1);

    if (result == NULL)
    {
        return NULL;
    }

    const char *src = line;
    char *dst = result;

    while ((pos = strstr(src, old_text)) != NULL)
    {
        size_t part_len = (size_t)(pos - src);

        memcpy(dst, src, part_len);
        dst += part_len;

        memcpy(dst, new_text, new_len);
        dst += new_len;

        src = pos + old_len;
    }

    strcpy(dst, src);

    return result;
}


char *add_prefix(const char *line, const char *prefix)
{
    size_t line_len = strlen(line);
    size_t prefix_len = strlen(prefix);

    if (line_len == SIZE_MAX || prefix_len > SIZE_MAX - line_len - 1)
    {
        return NULL;
    }

    char *result = malloc(line_len + prefix_len + 1);

    if (result == NULL)
    {
        return NULL;
    }

    strcpy(result, prefix);
    strcat(result, line);

    return result;
}



char *add_suffix(const char *line, const char *suffix)
{
    size_t line_len = strlen(line);
    size_t suffix_len = strlen(suffix);

    if (line_len == SIZE_MAX || suffix_len > SIZE_MAX - line_len - 1)
    {
        return NULL;
    }

    char *result = malloc(line_len + suffix_len + 1);

    if (result == NULL)
    {
        return NULL;
    }

    strcpy(result, line);
    strcat(result, suffix);

    return result;
}



char *read_line(FILE *file, int *error)
{
    size_t capacity = 128;
    size_t length = 0;

    char *line = malloc(capacity);

    if (line == NULL)
    {
        *error = 1;
        return NULL;
    }

    int ch;

    while ((ch = fgetc(file)) != EOF)
    {
        if (length + 2 >= capacity)
        {
            if (capacity > SIZE_MAX / 2)
            {
                free(line);
                *error = 1;
                return NULL;
            }

            capacity *= 2;

            char *temp = realloc(line, capacity);

            if (temp == NULL)
            {
                free(line);
                *error = 1;
                return NULL;
            }

            line = temp;
        }

        line[length++] = (char)ch;

        if (ch == '\n')
        {
            break;
        }
    }

    if (ferror(file))
    {
        free(line);
        *error = 1;
        return NULL;
    }

    if (length == 0 && ch == EOF)
    {
        free(line);
        return NULL;
    }

    line[length] = '\0';

    return line;
}