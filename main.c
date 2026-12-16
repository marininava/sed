#include <stdio.h>
#include <windows.h>
#include <stdlib.h>
#include <string.h>

#include "operations.h"

int main(int argc, char *argv[])
{
    // Проверяем количество аргументов
    if (argc < 3)
    {
        fprintf(stderr, "Ошибка: недостаточно аргументов.\n");
        return 1;
    }

    // Проверяем выбранную команду
    if (strcmp(argv[2], "-r") == 0)
    {
        if (argc != 5)
        {
            fprintf(stderr, "Ошибка: для команды -r необходимо указать старый и новый текст.\n");
            return 1;
        }
    }
    else if (strcmp(argv[2], "-d") == 0 || strcmp(argv[2], "-p") == 0 || strcmp(argv[2], "-s") == 0)
    {
        if (argc != 4)
        {
            fprintf(stderr, "Ошибка: для выбранной команды необходимо указать один текст.\n");
            return 1;
        }
    }
    else
    {
        fprintf(stderr, "Ошибка: неизвестная команда.\n");
        return 1;
    }
    
    const char *command = argv[2];
    const char *first_text = argv[3];
    const char *second_text = NULL;

    if (strcmp(command, "-r") == 0)
    {
        second_text = argv[4];
    }

    if ((strcmp(command, "-r") == 0 || strcmp(command, "-d") == 0) && first_text[0] == '\0')
    {
        fprintf(stderr, "Ошибка: текст для поиска не может быть пустым.\n");

        return 1;
    }

    FILE *file = fopen(argv[1], "r");

    if (file == NULL)
    {
        fprintf(stderr, "Ошибка: не удалось открыть файл.\n");
        return 1;
    }

    size_t path_len = strlen(argv[1]);
    
    char *temp_path = malloc(path_len + 5);

    if (temp_path == NULL)
    {
        fprintf(stderr, "Ошибка: недостаточно памяти.\n");
        fclose(file);
        return 1;
    }

    snprintf(temp_path, path_len + 5, "%s.tmp", argv[1]);

    FILE *temp_file = fopen(temp_path, "w");

    if (temp_file == NULL)
    {
        fprintf(stderr, "Ошибка: не удалось создать временный файл.\n");
        free(temp_path);
        fclose(file);
        return 1;
    }

    int read_error = 0;
    char *line;

    int processing_error = 0;

    while ((line = read_line(file, &read_error)) != NULL)
    {
        size_t len = strlen(line);
        int has_newline = (len > 0 && line[len - 1] == '\n');

        if (has_newline)
        {
            line[len - 1] = '\0';
        }

        // Команда -d: удаляем подходящие строки
        if (strcmp(command, "-d") == 0)
        {
            if (delete_line(line, first_text))
            {
                free(line);
                continue;
            }
        }

        char *result = line;

        // Команда -r: замена текста
        if (strcmp(command, "-r") == 0)
        {
            result = replace_text(line, first_text, second_text);
        }
        // Команда -p: добавление текста в начало
        else if (strcmp(command, "-p") == 0)
        {
            result = add_prefix(line, first_text);
        }
        // Команда -s: добавление текста в конец
        else if (strcmp(command, "-s") == 0)
        {
            result = add_suffix(line, first_text);
        }

        if (result == NULL)
        {
            fprintf(stderr, "Ошибка: не удалось обработать строку.\n");
            free(line);
            processing_error = 1;
            break;
        }

        if (fputs(result, temp_file) == EOF ||
            (has_newline && fputc('\n', temp_file) == EOF))
        {
            fprintf(stderr, "Ошибка: не удалось записать строку.\n");
            processing_error = 1;
        }

        if (result != line)
        {
            free(result);
        }

        free(line);

        if (processing_error)
        {
            break;
        }
    }

    if (read_error)
    {
        fprintf(stderr, "Ошибка: не удалось прочитать файл.\n");
        processing_error = 1;
    }

    if (fclose(file) != 0)
    {
        fprintf(stderr, "Ошибка при закрытии исходного файла.\n");
        processing_error = 1;
    }

    if (fclose(temp_file) != 0)
    {
        fprintf(stderr, "Ошибка при закрытии временного файла.\n");
        processing_error = 1;
    }

    if (processing_error)
    {
        remove(temp_path);
        free(temp_path);
        return 1;
    }

    // Заменяем исходный файл обработанным
    if (!MoveFileExA(temp_path, argv[1], MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        fprintf(stderr, "Ошибка: не удалось заменить исходный файл. Код: %lu\n",
                (unsigned long)GetLastError());

        remove(temp_path);
        free(temp_path);
        return 1;
    }

    free(temp_path);

return 0;
}