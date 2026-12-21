#include <stdio.h>
#include <stdlib.h>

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

dyn_arr *init_dyn_arr(dyn_arr *old_array);
void add_to_dyn_arr(dyn_arr *array, procces *value);
void swap_procces(procces *a, procces *b);
void sort_arr(dyn_arr *array);

#define KOEF_CAP (2)

int main(void) {


    return 0;
}

dyn_arr *init_dyn_arr(dyn_arr *old_array) {

    dyn_arr *new_dyn_array = calloc(sizeof(dyn_arr), 1);
    if (new_dyn_array == NULL) {
        return NULL;
    }

    procces **new_arr = realloc(old_array->arr, old_array->cap * KOEF_CAP + 1);
    if (new_arr == NULL) {
        free(new_dyn_array);
        return NULL;
    }

    new_dyn_array->arr = new_arr;
    new_dyn_array->cap = old_array->cap * KOEF_CAP + 1;
    new_dyn_array->size = old_array->size;

    for (int i = 0; i < old_array->size; i++) {
        free(old_array->arr[i]);
    }
    free(old_array->arr);
    free(old_array);

    return new_dyn_array;
}

void add_to_dyn_arr(dyn_arr *array, procces *value) {

    if (array->size == array->cap) {
        array = init_dyn_arr(array);
        if (array == NULL) {
            for (int i = 0; i < array->size; i++) {
                free(array->arr[i]);
            }
            free(array->arr);
            free(array);
            return NULL;
        }
    }

    array->arr[array->size++] = value;

    return;
}

void swap_procces(procces *a, procces *b) {

    procces tmp = *a;
    *a = *b;
    *b = tmp;

    return;
}

void sort_arr(dyn_arr *array) {

    for (int i = 0; i < array->size - 1; i++) {
        for (int j = i + 1; j < array->size; j++) {
            if (array->arr[i] > array->arr[j]) {
                swap_procces(array->arr[i], array->arr[j]);
            }
        }
    }

    return;
}