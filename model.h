#ifndef MODEL_H
#define MODEL_H

#include <stddef.h>
#include "tokenizer.h"

typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;

typedef struct {
    size_t length;
    JsonValue **items;
} JsonArray;

typedef struct JsonObjectEntry {
    char *key;
    JsonValue *value;
    struct JsonObjectEntry *next;
} JsonObjectEntry;

typedef struct {
    JsonObjectEntry *head;
} JsonObject;

struct JsonValue {
    JsonType type;
    union {
        double number;
        char *string;
        int boolean;
        JsonArray *array;
        JsonObject *object;
    } as;
};

// parse / stringify / pretty / free
JsonValue* json_parse(const char *input);        // returns tree or NULL on parse error
char* json_stringify(const JsonValue *v);        // compact JSON (heap, caller frees)
char* json_pretty_print(const JsonValue *v);    // pretty JSON (heap, caller frees)
void json_free(JsonValue *v);

// dict-like APIs (each returns a NEW JsonValue* of type JSON_ARRAY; caller frees with json_free)
JsonValue* json_object_keys(const JsonObject *obj);
JsonValue* json_object_values(const JsonObject *obj);   // shallow references inside; array wrapper owned
JsonValue* json_object_items(const JsonObject *obj);    // array of [key, value] arrays
// accessors
JsonValue* json_object_get(const JsonObject *obj, const char *key, JsonValue *default_value); // shallow
JsonValue* json_object_get_deep(const JsonObject *obj, const char *key); // recursive find

#endif
