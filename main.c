#include "model.h"
#include "view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    while (1) {
        display_prompt();
        char *input = get_input();
        if (!input || strlen(input)==0) {
            free(input);
            break; // exit
        }

        JsonValue *root = json_parse(input);
        free(input);

        if (!root) {
            show_error("Failed to parse JSON.");
            continue;
        }

        char *compact = json_stringify(root);
        char *pretty = json_pretty_print(root);
        show_output("Compact JSON", compact);
        show_output("Pretty JSON", pretty);
        free(compact);
        free(pretty);

        if (root->type == JSON_OBJECT) {
            JsonObject *obj = root->as.object;

            JsonValue *keys = json_object_keys(obj);
            char *s1 = json_stringify(keys);
            show_output("Keys", s1);
            free(s1);
            json_free(keys);

            JsonValue *values = json_object_values(obj);
            char *s2 = json_stringify(values);
            show_output("Values", s2);
            free(s2);
            json_free(values);

            JsonValue *items = json_object_items(obj);
            char *s3 = json_stringify(items);
            show_output("Items", s3);
            free(s3);
            json_free(items);

            JsonValue *nameVal = json_object_get(obj, "name", NULL);
            if (nameVal && nameVal->type == JSON_STRING) {
                printf("name = %s\n\n", nameVal->as.string);
            }
        }

        json_free(root);
    }
    return 0;
}
