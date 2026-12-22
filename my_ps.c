#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <dirent.h>
#include <stdbool.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

typedef struct Proccess_s {
    int Pid;
    int PPid;
    char S;
    int RSS;
    char *Name;
    char *cmd;
} procces;

typedef struct Dyn_arr_s {
    procces **arr;
    size_t size;
    size_t cap;
} dyn_arr;

bool is_num_name(char *name);
dyn_arr *init_dyn_arr(dyn_arr *old_array);
void add_to_dyn_arr(dyn_arr *array, procces *value);
void swap_procces(procces *a, procces *b);
void sort_arr(dyn_arr *array);
int search_dir(DIR *root, dyn_arr *array);
bool take_value(int subdir, dyn_arr *array);
int print_dyn_arr(dyn_arr *array, int argc, char *argv[]);

#define KOEF_CAP (2)

int main(int argc, char *argv[]) {

    DIR *dir_proc = opendir("/proc");
    if (dir_proc == NULL) {
        return 1;
    }

    dyn_arr *array = calloc(1, sizeof(dyn_arr));
    if (array == NULL) {
        closedir(dir_proc);
        return 1;
    }

    int code = search_dir(dir_proc, array);
    closedir(dir_proc);

    if (code == 0) {
        sort_arr(array);

        code = print_dyn_arr(array, argc, argv);
        if (code == 2) {
            fprintf(stderr, "%d\n", 2);
        }
        else if(code == 3) {
            fprintf(stderr, "%d\n", 3);
        }
    }
    for (int i = 0; i < array->size; i++) {
        free(array->arr[i]->Name);
        free(array->arr[i]->cmd);
        free(array->arr[i]);
    }
    free(array->arr);
    free(array);

    return code;
}

dyn_arr *init_dyn_arr(dyn_arr *old_array) {

    size_t new_cap = old_array->cap * KOEF_CAP + 1;
    procces **new_arr = realloc(old_array->arr, new_cap * sizeof *new_arr);
    if (new_arr == NULL) {
        return NULL;
    }

    old_array->arr = new_arr;
    old_array->cap = new_cap;

    return old_array;
}

void add_to_dyn_arr(dyn_arr *array, procces *value) {

    if (array->size == array->cap && init_dyn_arr(array) == NULL) {
        errno = -1;
    }
    else {
        array->arr[array->size++] = value;
    }

    return;
}

void swap_procces(procces *a, procces *b) {

    procces tmp = *a;
    *a = *b;
    *b = tmp;

    return;
}

void sort_arr(dyn_arr *array) {

    for (size_t i = 0; i < array->size - 1; i++) {
        for (size_t j = i + 1; j < array->size; j++) {
            if (array->arr[i]->Pid > array->arr[j]->Pid) {
                swap_procces(array->arr[i], array->arr[j]);
            }
        }
    }

    return;
}

bool is_num_name(char *name) {

    size_t tmp = strspn(name, "0123456789");
    return tmp > 0 && name[tmp] == '\0';
}

int search_dir(DIR *root, dyn_arr *array) {

    for (;;) {
        struct dirent *entry = readdir(root);
        if (entry == NULL) {
            break;
        }

        char *name = entry->d_name;
        if (is_num_name(name) == false) {
            continue;
        }

        int subdir = openat(dirfd(root), name, O_RDONLY | O_DIRECTORY);
        if (subdir == -1) {
            continue;
        }

        take_value(subdir, array);
        close(subdir);
    }

    return 0;
}

bool take_value(int subdir, dyn_arr *array) {

    int status = openat(subdir, "status", O_RDONLY);
    if (status == -1) {
        return false;
    }
    FILE *file_status = fdopen(status, "r");
    if (file_status == NULL) {
        close(status);
        return false;
    }

    int cmdline = openat(subdir, "cmdline", O_RDONLY);
    if (cmdline == -1) {
        fclose(file_status);
        return false;
    }
    FILE *file_cmdline = fdopen(cmdline, "r");
    if (file_cmdline == NULL) {
        close(cmdline);
        fclose(file_status);
        return false;
    }

    procces *new_value = calloc(1, sizeof(procces));
    if (new_value == NULL) {
        fclose(file_status);
        fclose(file_cmdline);
        return false;
    }
    new_value->RSS = 0;

    char *line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, file_status) >= 0) {

        char *diff = strchr(line, ':');
        if (diff == NULL) {
            continue;
        }

        *diff = '\0';
        char *value = diff + 1;

        if (*value == '\t') {
            value++;
        }
        else {
            value += strspn(value, " ");
        }
        value[strcspn(value, "\r\n")] = '\0';

        if (strcmp(line, "Pid") == 0) {
            new_value->Pid = (int)strtol(value, NULL, 10);
        }
        else if (strcmp(line, "PPid") == 0) {
            new_value->PPid = (int)strtol(value, NULL, 10);
        }
        else if (strcmp(line, "State") == 0) {
            new_value->S = value[strspn(value, " \t")];
        }
        else if (strcmp(line, "VmRSS") == 0) {
            new_value->RSS = (int)strtol(value, NULL, 10);
        }
        else if (strcmp(line, "Name") == 0) {
            new_value->Name = strdup(value);
            if (new_value->Name == NULL) {
                return false;
            }
        }
    }
    free(line);
    fclose(file_status);

    char buf[61];
    size_t length = fread(buf, 1, sizeof buf, file_cmdline);
    fclose(file_cmdline);
    if (length > 0) {
        if (length == sizeof buf) {
            length--;
        }
        else if (buf[length - 1] == '\0') {
            length--;
        }
        for (size_t i = 0; i < length; i++) {
            if (buf[i] == '\0') {
                buf[i] = ' ';
            }
        }
        buf[length] = '\0';
        new_value->cmd = strdup(buf);
    }
    else {
        new_value->cmd = NULL;
    }

    add_to_dyn_arr(array, new_value);
    if (errno == -1) {
        return false;
    }
    return true;
}

int print_dyn_arr(dyn_arr *array, int argc, char *argv[]) {

    int total = 0;
    if (argc > 1) {
        if (argc != 3) {
            return 2;
        }

        if (strcmp(argv[1], "-s") == 0) {
            printf("PID     PPID    S RSS(KiB) Name     cmd\n");
            for (size_t i = 0; i < array->size; i++) {
                procces *cur = array->arr[i];
                if (strchr(argv[2], cur->S) != NULL) {
                    if (cur->cmd != NULL) {
                        total++;
                        printf("%d      %d     %c %d    %s      %s\n", cur->Pid, cur->PPid, cur->S, cur->RSS, cur->Name, cur->cmd);
                    }
                    else {
                        total++;
                        printf("%d      %d     %c %d    %s      [%s]\n", cur->Pid, cur->PPid, cur->S, cur->RSS, cur->Name, cur->Name);
                    }
                }
            }
            printf("Total: %d\n", total);
            return 0;
        }

        else if (strcmp(argv[1], "-p") == 0) {
            int pid = (int)strtol(argv[2], NULL, 10);
            printf("PID     PPID    S RSS(KiB) Name     cmd\n");
            for (size_t i = 0; i < array->size; i++) {
                procces *cur = array->arr[i];
                if (cur->Pid == pid) {
                    if (cur->cmd != NULL) {
                        total++;
                        printf("%d      %d     %c %d    %s      %s\n", cur->Pid, cur->PPid, cur->S, cur->RSS, cur->Name, cur->cmd);
                    }
                    else {
                        total++;
                        printf("%d      %d     %c %d    %s      [%s]\n", cur->Pid, cur->PPid, cur->S, cur->RSS, cur->Name, cur->Name);
                    }
                }
            }
            if (total == 0) {
                return 3;
            }
            printf("Total: %d\n", total);
            return 0;
        }
        else {
            return 2;
        }
    }
    printf("PID     PPID    S RSS(KiB) Name     cmd\n");
    for (size_t i = 0; i < array->size; i++) {
        procces *cur = array->arr[i];
        if (cur->cmd != NULL) {
            total++;
            printf("%d      %d     %c %d    %s      %s\n", cur->Pid, cur->PPid, cur->S, cur->RSS, cur->Name, cur->cmd);
        }
        else {
            total++;
            printf("%d      %d     %c %d    %s      [%s]\n", cur->Pid, cur->PPid, cur->S, cur->RSS, cur->Name, cur->Name);
        }
    }
    printf("Total: %d\n", total);

    return 0;
}