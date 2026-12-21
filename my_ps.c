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

dyn_arr *init_dyn_arr(dyn_arr *old_array, size_t new_size);
void add_to_dyn_arr(dyn_arr *arrat, procces *value);
void swap_procces(procces *a, procces *b);
void sort_arr(dyn_arr *array);

int main(void) {

    return 0;
}

dyn_arr *init_dyn_arr(dyn_arr *old_array, size_t new_size) {

}

void add_to_dyn_arr(dyn_arr *arrat, procces *value) {

}

void swap_procces(procces *a, procces *b) {

    procces tmp = *a;
    *a = *b;
    *b = tmp;

    return;
}

void sort_arr(dyn_arr *array) {

};
