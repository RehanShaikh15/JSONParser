#include "model.h"
#include "view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    while (1) {
        display_prompt();
        char *input = get_input();
        if (!input) break;
        if (strlen(input) == 0) { free(input); break; }

        JsonValue *root = json_parse(input);
        free(input);

        if (!root) {
            show_error("Failed to parse JSON. (Ensure valid JSON and no trailing tokens)");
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
            char *ks = json_stringify(keys);
            show_output("keys()", ks);
            free(ks);
            json_free(keys); // keys() returns a new array of string copies

            JsonValue *values = json_object_values(obj);
            char *vs = json_stringify(values);
            show_output("values()", vs);
            free(vs);
            // json_object_values returns an array that references parent's values (shallow)
            // we must free only the array wrapper and wrappers created (not the referenced values)
            // free the array structure and wrapper values (but not the referenced values)
            if (values) {
                // free each item wrapper? values array stores shallow pointers to existing JsonValue,
                // so we must free the array container but not the items themselves.
                for (size_t i = 0; i < values->as.array->length; ++i) {
                    // nothing to free for shallow references
                }
                // free the array container:
                free(values->as.array->items);
                free(values->as.array);
                free(values);
            }

            JsonValue *items = json_object_items(obj);
            char *is = json_stringify(items);
            show_output("items()", is);
            free(is);
            // items holds pair arrays: the first element of each pair is a newly allocated string value
            // json_free(items) will free pair arrays and their string items, but won't free referenced values
            json_free(items);

            // json_object_get (shallow)
            JsonValue *nameVal = json_object_get(obj, "name", NULL);
            if (nameVal && nameVal->type == JSON_STRING) {
                printf("get('name') = %s\n\n", nameVal->as.string);
            } else {
                printf("get('name') = (not found or not a string)\n\n");
            }

            // deep get example
            JsonValue *deep = json_object_get_deep(obj, "web");
            if (deep) {
                char *d = json_stringify(deep);
                show_output("get_deep('web')", d);
                free(d);
            } else {
                show_output("get_deep('web')", "(not found)");
            }
        }

        json_free(root);
    }

    return 0;
}
