#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>

int main(void) {
	//получаем имя файла
    char filename[256];

    // Получение имени файла
    printf("Введите имя файла: ");

    if (fgets(filename, sizeof(filename), stdin) == NULL) {
        fprintf(stderr, "Ошибка чтения имени файла\n");
        return 1;
    }

    filename[strcspn(filename, "\n")] = '\0';

    if (filename[0] == '\0') {
        fprintf(stderr, "Пустое имя файла\n");
        return 1;
    }

    // Игнорирование SIGPIPE, чтобы можно было обработать EPIPE
    signal(SIGPIPE, SIG_IGN);

    // Создание каналов
    int pipe1[2];
    int pipe2[2];

    if (pipe(pipe1) == -1) {
        perror("pipe1");
        return 1;
    }

    if (pipe(pipe2) == -1) {
        perror("pipe2");
        close(pipe1[0]);
        close(pipe1[1]);
        return 1;
    }

    // Создание дочернего процесса
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);

        return 1;
    }

    if (pid == 0) {
        // Дочерний процесс

        if (dup2(pipe1[0], STDIN_FILENO) == -1 ||
            dup2(pipe2[1], STDOUT_FILENO) == -1) {
            perror("dup2");
            _exit(126);
        }

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);

        execl("./child", "child", filename, (char *)NULL);

        perror("execl");
        _exit(127);
    }
    else {
        // Родительский процесс

        close(pipe1[0]);
        close(pipe2[1]);

        char *line = NULL;
        size_t capacity = 0;
        ssize_t length;

        printf("Вводите числа через пробел.\n");
        printf("Для завершения нажмите Ctrl+D.\n");

        int write_error = 0;

        while ((length = getline(&line, &capacity, stdin)) != -1) {
            size_t sent = 0;

            while (sent < (size_t)length) {
                ssize_t n = write(pipe1[1], line + sent,
                                  (size_t)length - sent);

                if (n == -1) {
                    if (errno == EINTR)
                        continue;

                    perror("write");
                    write_error = 1;
                    break;
                }

                sent += (size_t)n;
            }

            if (write_error)
                break;
        }

        free(line);

        close(pipe1[1]);

        // Получение ответа от дочернего процесса
        char buffer[256];
        ssize_t bytes;

        while ((bytes = read(pipe2[0], buffer, sizeof(buffer) - 1)) > 0) {
            buffer[bytes] = '\0';
            printf("%s", buffer);
        }

        if (bytes == -1)
            perror("read");

        close(pipe2[0]);

        // Ожидание завершения дочернего процесса
        int status;

        if (waitpid(pid, &status, 0) == -1) {
            perror("waitpid");
            return 1;
        }

        if (WIFEXITED(status)) {
            printf("\nДочерний процесс завершился с кодом %d\n",
                   WEXITSTATUS(status));
        }
        else {
            printf("\nДочерний процесс завершился аварийно\n");
        }
    }

    return 0;
}