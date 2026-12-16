#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "operations.h"

static void print_usage(const char *program)
{
    fprintf(stderr,
        "Использование:\n"
        "  %s file -r \"old\" \"new\"\n"
        "  %s file -d \"text\"\n"
        "  %s file -p \"prefix\"\n"
        "  %s file -s \"suffix\"\n",
        program, program, program, program);
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    const char *command = argv[2];

    int expected_argc;

    if (strcmp(command, "-r") == 0) {
        expected_argc = 5;
        if (argc == expected_argc && argv[3][0] == '\0') {
            fprintf(stderr, "Ошибка: шаблон замены не должен быть пустым.\n");
            return 1;
        }
    } else if (strcmp(command, "-d") == 0) {
        expected_argc = 4;
        if (argc == expected_argc && argv[3][0] == '\0') {
            fprintf(stderr, "Ошибка: текст для удаления не должен быть пустым.\n");
            return 1;
        }
    } else if (strcmp(command, "-p") == 0 ||
               strcmp(command, "-s") == 0) {
        expected_argc = 4;
    } else {
        fprintf(stderr, "Ошибка: неизвестная команда.\n");
        print_usage(argv[0]);
        return 1;
    }

    if (argc != expected_argc) {
        fprintf(stderr, "Ошибка: неверное количество аргументов.\n");
        print_usage(argv[0]);
        return 1;
    }

    FILE *input = fopen(filename, "rb");
    if (input == NULL) {
        perror("Не удалось открыть исходный файл");
        return 1;
    }

    struct stat file_info;
    if (stat(filename, &file_info) != 0) {
        perror("Не удалось получить информацию о файле");
        fclose(input);
        return 1;
    }

    size_t temp_len = strlen(filename) + sizeof(".tmp.XXXXXX");
    char *temp_path = malloc(temp_len);

    if (temp_path == NULL) {
        fprintf(stderr, "Ошибка: недостаточно памяти.\n");
        fclose(input);
        return 1;
    }

    snprintf(temp_path, temp_len, "%s.tmp.XXXXXX", filename);

    int temp_fd = mkstemp(temp_path);
    if (temp_fd == -1) {
        perror("Не удалось создать временный файл");
        free(temp_path);
        fclose(input);
        return 1;
    }

    if (fchmod(temp_fd, file_info.st_mode & 07777) != 0) {
        perror("Не удалось установить права временного файла");
        close(temp_fd);
        unlink(temp_path);
        free(temp_path);
        fclose(input);
        return 1;
    }

    FILE *output = fdopen(temp_fd, "wb");
    if (output == NULL) {
        perror("Не удалось открыть временный файл");
        close(temp_fd);
        unlink(temp_path);
        free(temp_path);
        fclose(input);
        return 1;
    }

    int error = 0;
    int read_error = 0;

    char *line;

    while ((line = read_line(input, &read_error)) != NULL) {
        size_t length = strlen(line);
        int has_newline = (length > 0 && line[length - 1] == '\n');

        if (has_newline) {
            line[length - 1] = '\0';
        }

        char *result = NULL;
        int skip_line = 0;

        if (strcmp(command, "-r") == 0) {
            result = replace_text(line, argv[3], argv[4]);
        } else if (strcmp(command, "-d") == 0) {
            skip_line = delete_line(line, argv[3]);
        } else if (strcmp(command, "-p") == 0) {
            result = add_prefix(line, argv[3]);
        } else if (strcmp(command, "-s") == 0) {
            result = add_suffix(line, argv[3]);
        }

        if (!skip_line) {
            if (strcmp(command, "-d") == 0) {
                result = line;
            }

            if (result == NULL) {
                fprintf(stderr, "Ошибка: не удалось обработать строку.\n");
                error = 1;
            } else {
                if (fputs(result, output) == EOF ||
                    (has_newline && fputc('\n', output) == EOF)) {
                    perror("Ошибка записи");
                    error = 1;
                }
            }
        }

        if (strcmp(command, "-d") != 0 &&
            strcmp(command, "-p") != 0 &&
            strcmp(command, "-s") != 0) {
            free(result);
        } else if (strcmp(command, "-p") == 0 ||
                   strcmp(command, "-s") == 0) {
            free(result);
        }

        free(line);

        if (error) {
            break;
        }
    }

    if (read_error) {
        fprintf(stderr, "Ошибка чтения исходного файла.\n");
        error = 1;
    }

    if (fclose(input) != 0) {
        perror("Ошибка закрытия исходного файла");
        error = 1;
    }

    if (fclose(output) != 0) {
        perror("Ошибка закрытия временного файла");
        error = 1;
    }

    if (!error && rename(temp_path, filename) != 0) {
        perror("Не удалось заменить исходный файл");
        error = 1;
    }

    if (error) {
        unlink(temp_path);
    }

    free(temp_path);

    return error ? 1 : 0;
}