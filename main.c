#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model.h"
#include "view.h"

int main(void) {
    printf("JSON parser (empty line to exit)\n");
    while (1) {
        printf("Enter JSON > ");
        fflush(stdout);
        char *input = view_get_input();
        if (!input) break;
        if (input[0] == '\0') { free(input); break; }

        JsonValue *root = json_parse(input);
        free(input);

        if (!root) {
            view_show_error("Failed to parse JSON (invalid input or trailing tokens).");
            continue;
        }

        char *compact = json_stringify(root);
        char *pretty  = json_pretty_print(root);

        view_show("Compact JSON:", compact);
        view_show("Pretty JSON:", pretty);

        free(compact);
        free(pretty);

        if (root->type == JSON_OBJECT) {
            JsonValue *k = json_object_keys(root->as.object);
            char *ks = json_stringify(k);
            view_show("keys():", ks);
            free(ks);
            json_free(k);

            JsonValue *vals = json_object_values(root->as.object);
            char *vs = json_stringify(vals);
            view_show("values() (shallow):", vs);
            free(vs);
            // free only container (shallow references inside)
            if (vals) { free(vals->as.array->items); free(vals->as.array); free(vals); }

            JsonValue *items = json_object_items(root->as.object);
            char *is = json_stringify(items);
            view_show("items():", is);
            free(is);
            json_free(items);


        }

        json_free(root);
    }
    printf("Goodbye\n");
    return 0;
}
