#include "view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void display_prompt(void) {
    printf("Enter JSON (empty line to exit) > ");
    fflush(stdout);
}

char* get_input(void) {
    size_t cap = 4096;
    char *buf = malloc(cap);
    if (!fgets(buf, (int)cap, stdin)) { free(buf); return NULL; }
    // remove trailing newline
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
    return buf;
}

void show_output(const char *title, const char *content) {
    printf("%s:\n%s\n\n", title, content ? content : "(null)");
}

void show_error(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg);
}
