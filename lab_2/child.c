#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <math.h>

int main(int argc, char *argv[]) {

    // Проверка аргументов командной строки
    if (argc != 2) {
        fprintf(stdout, "Ошибка: не указано имя файла\n");
        return 1;
    }

    // Открытие файла для записи
    FILE *file = fopen(argv[1], "w");

    if (file == NULL) {
        fprintf(stdout, "Ошибка открытия файла: %s\n", argv[1]);
        return 1;
    }

    char *line = NULL; //указатель на считываемую строку
    size_t capacity = 0; //размер памяти под эту строку
    ssize_t length; 

    int line_number = 0; // счетчик обработанных строк

    // Чтение входных строк
    while ((length = getline(&line, &capacity, stdin)) != -1) {

        line_number++;

        char *ptr = line; //указатель для перемещения по строке
        float sum = 0.0f; 
        int count = 0; //колво найденных чисел
        int error = 0; //флаг ошибки

        // Обработка всех чисел в строке
        while (*ptr != '\0') {

            // Пропускаем пробельные символы
            while (isspace((unsigned char)*ptr))
                ptr++;

            if (*ptr == '\0')
                break;

            // Преобразуем текст в число float
            errno = 0;
            char *end;

            float number = strtof(ptr, &end);

            if (end == ptr || errno == ERANGE || !isfinite(number)) {
                error = 1;
                break;
            }

            // Проверяем корректность суммы
            float new_sum = sum + number;

            if (!isfinite(new_sum)) {
                error = 1;
                break;
            }

            sum = new_sum;
            count++;

            ptr = end;

            // Между числами должны быть пробелы
            if (*ptr != '\0' && !isspace((unsigned char)*ptr)) {
                error = 1;
                break;
            }
        }

        // Проверяем результат обработки строки
        if (error || count == 0) {
            fprintf(stdout,
                    "Ошибка обработки строки %d\n",
                    line_number);

            free(line);
            fclose(file);
            return 2;
        }

        // Записываем сумму в файл
        if (fprintf(file, "%.9g\n", (double)sum) < 0) {
            fprintf(stdout, "Ошибка записи в файл\n");

            free(line);
            fclose(file);
            return 3;
        }
    }

    // Проверяем ошибки чтения
    if (ferror(stdin)) {
        fprintf(stdout, "Ошибка чтения входного потока\n");

        free(line);
        fclose(file);
        return 4;
    }

    // Освобождаем память
    free(line);

    // Закрываем файл
    if (fclose(file) == EOF) {
        fprintf(stdout, "Ошибка закрытия файла\n");
        return 3;
    }

    fprintf(stdout, "Обработка завершена успешно\n");

    return 0;
}