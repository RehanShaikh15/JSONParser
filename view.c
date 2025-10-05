#include "view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void display_prompt() {
    printf("Enter JSON > ");
    fflush(stdout);
}

char* get_input() {
    char buffer[4096];
    if (!fgets(buffer, sizeof(buffer), stdin)) return NULL;
    buffer[strcspn(buffer, "\n")] = '\0';
    return strdup(buffer);
}

void show_output(const char *title, const char *content) {
    printf("%s:\n%s\n\n", title, content);
}

void show_error(const char *error_message) {
    fprintf(stderr, "Error: %s\n", error_message);
}
