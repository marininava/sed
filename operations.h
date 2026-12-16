#ifndef OPERATIONS_H
#define OPERATIONS_H

#include <stdio.h>

char *replace_text(const char *line, const char *old_text,
                   const char *new_text);

int delete_line(const char *line, const char *text);

char *add_prefix(const char *line, const char *prefix);

char *add_suffix(const char *line, const char *suffix);

char *read_line(FILE *file, int *error);

#endif