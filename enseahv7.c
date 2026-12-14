#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <fcntl.h>

#define BUFFER_SIZE 1024
#define MAX_ARGS 64
#define LONG_STR_SIZE 24
#define BASE_10 10
#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L
#define FILE_MODE 0644

#define WELCOME_MSG "Welcome to ENSEA Tiny Shell.\nType 'exit' to quit.\n"
#define DEFAULT_PROMPT "enseash % "
#define PROMPT_START "enseash ["
#define PROMPT_CODE_SEP ":"
#define PROMPT_TIME_SEP "|"
#define PROMPT_TIME_UNIT "ms"
#define PROMPT_END "] % "
#define EXIT_LABEL "exit"
#define SIGN_LABEL "sign"
#define REDIR_IN "<"
#define REDIR_OUT ">"
#define ERR_CMD_NOT_FOUND "Command not found\n"
#define ERR_OPEN_FILE "Failed to open redirection file\n"
#define BYE_MSG "Bye bye...\n"

void display_message(const char *msg) {
    write(STDOUT_FILENO, msg, strnlen(msg, BUFFER_SIZE));
}

void display_long(long value) {
    char num_buf[LONG_STR_SIZE];
    int idx = LONG_STR_SIZE - 1;

    if (value <= 0) {
        write(STDOUT_FILENO, "0", 1);
        return;
    }

    while (value > 0 && idx >= 0) {
        num_buf[idx--] = (char)('0' + (value % BASE_10));
        value /= BASE_10;
    }

    write(STDOUT_FILENO, &num_buf[idx + 1], (size_t)(LONG_STR_SIZE - 1 - idx));
}

void display_status(const char *label, int code, long duration_ms) {
    display_message(PROMPT_START);
    display_message(label);
    display_message(PROMPT_CODE_SEP);
    display_long((long)code);
    display_message(PROMPT_TIME_SEP);
    display_long(duration_ms);
    display_message(PROMPT_TIME_UNIT);
    display_message(PROMPT_END);
}

void display_prompt(int has_previous_cmd, int status, long duration_ms) {
    if (!has_previous_cmd) {
        display_message(DEFAULT_PROMPT);
        return;
    }

    if (WIFEXITED(status)) {
        display_status(EXIT_LABEL, WEXITSTATUS(status), duration_ms);
    } else if (WIFSIGNALED(status)) {
        display_status(SIGN_LABEL, WTERMSIG(status), duration_ms);
    }
}

ssize_t read_command(char *buffer) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, BUFFER_SIZE - 1);
    if (bytes_read > 0) {
        buffer[bytes_read - 1] = '\0';
    }
    return bytes_read;
}

int is_delimiter(char c) {
    return (c == ' ' || c == '\t');
}

/* Splits the command line into tokens terminated by NULL */
int parse_arguments(char *command, char **args) {
    int argc = 0;
    size_t idx = 0;
    size_t len = strnlen(command, BUFFER_SIZE);

    while (idx < len && argc < MAX_ARGS - 1) {
        while (idx < len && is_delimiter(command[idx])) {
            command[idx++] = '\0';
        }
        if (idx >= len) {
            break;
        }
        args[argc++] = &command[idx];
        while (idx < len && !is_delimiter(command[idx])) {
            idx++;
        }
    }
    args[argc] = NULL;
    return argc;
}

/* Extracts '<' and '>' redirections and builds a clean argv array for execvp */
void extract_redirections(char **tokens, char **clean_args, char **in_file, char **out_file) {
    int token_idx = 0;
    int clean_idx = 0;
    *in_file = NULL;
    *out_file = NULL;

    while (tokens[token_idx] != NULL) {
        if (strncmp(tokens[token_idx], REDIR_IN, BUFFER_SIZE) == 0 && tokens[token_idx + 1] != NULL) {
            *in_file = tokens[token_idx + 1];
            token_idx += 2;
        } else if (strncmp(tokens[token_idx], REDIR_OUT, BUFFER_SIZE) == 0 && tokens[token_idx + 1] != NULL) {
            *out_file = tokens[token_idx + 1];
            token_idx += 2;
        } else {
            clean_args[clean_idx++] = tokens[token_idx++];
        }
    }
    clean_args[clean_idx] = NULL;
}

/* Applies stdin/stdout file redirections inside the child process */
void apply_redirections(const char *in_file, const char *out_file) {
    if (in_file != NULL) {
        int fd_in = open(in_file, O_RDONLY);
        if (fd_in < 0) {
            display_message(ERR_OPEN_FILE);
            exit(EXIT_FAILURE);
        }
        dup2(fd_in, STDIN_FILENO);
        close(fd_in);
    }

    if (out_file != NULL) {
        int fd_out = open(out_file, O_WRONLY | O_CREAT | O_TRUNC, FILE_MODE);
        if (fd_out < 0) {
            display_message(ERR_OPEN_FILE);
            exit(EXIT_FAILURE);
        }
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }
}

long compute_elapsed_ms(struct timespec start, struct timespec end) {
    long sec_diff = end.tv_sec - start.tv_sec;
    long nsec_diff = end.tv_nsec - start.tv_nsec;
    return (sec_diff * MS_PER_SEC) + (nsec_diff / NS_PER_MS);
}

/* Forks and executes a command with optional redirections while measuring duration */
int execute_command(char **tokens, long *duration_ms) {
    struct timespec start_time;
    struct timespec end_time;
    char *clean_args[MAX_ARGS];
    char *in_file = NULL;
    char *out_file = NULL;
    int status = 0;

    extract_redirections(tokens, clean_args, &in_file, &out_file);
    if (clean_args[0] == NULL) {
        return status;
    }

    clock_gettime(CLOCK_MONOTONIC, &start_time);
    pid_t pid = fork();

    if (pid == 0) {
        apply_redirections(in_file, out_file);
        execvp(clean_args[0], clean_args);
        display_message(ERR_CMD_NOT_FOUND);
        exit(EXIT_FAILURE);
    } else if (pid > 0) {
        waitpid(pid, &status, 0);
        clock_gettime(CLOCK_MONOTONIC, &end_time);
        *duration_ms = compute_elapsed_ms(start_time, end_time);
    }

    return status;
}

int main(void) {
    char command[BUFFER_SIZE];
    char *tokens[MAX_ARGS];
    int status = 0;
    long duration_ms = 0;
    int has_previous_cmd = 0;

    display_message(WELCOME_MSG);

    while (1) {
        display_prompt(has_previous_cmd, status, duration_ms);

        ssize_t bytes_read = read_command(command);
        if (bytes_read <= 0) {
            display_message("\n");
            break;
        }

        int argc = parse_arguments(command, tokens);
        if (argc == 0) {
            continue;
        }
        if (strncmp(tokens[0], EXIT_LABEL, BUFFER_SIZE) == 0) {
            display_message(BYE_MSG);
            break;
        }

        status = execute_command(tokens, &duration_ms);
        has_previous_cmd = 1;
    }

    return EXIT_SUCCESS;
}
