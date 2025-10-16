#include "view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* view_get_input(void) {
    size_t cap = 8192;
    char *buf = malloc(cap);
    if (!fgets(buf, (int)cap, stdin)) { free(buf); return NULL; }
    size_t len = strlen(buf);
    if (len && buf[len - 1] == '\n') buf[len - 1] = '\0';
    return buf;
}

void view_show(const char *title, const char *content) {
    printf("%s\n%s\n\n", title ? title : "", content ? content : "(null)");
}

void view_show_error(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg ? msg : "(null)");
}
