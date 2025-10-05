#ifndef MODEL_H
#define MODEL_H

#include <stddef.h>

// Types of JSON values
typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;
typedef struct JsonArray JsonArray;
typedef struct JsonObject JsonObject;

// Array representation
struct JsonArray {
    size_t length;
    JsonValue **items;
};

// Object entry
typedef struct JsonObjectEntry {
    char *key;
    JsonValue *value;
    struct JsonObjectEntry *next;
} JsonObjectEntry;

// Object representation
struct JsonObject {
    JsonObjectEntry *head;
};

// JSON value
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

// Core API
JsonValue* json_parse(const char *input);
char* json_stringify(const JsonValue *value);
char* json_pretty_print(const JsonValue *value);
void json_free(JsonValue *value);

// Dict-like API
JsonValue* json_object_get(const JsonObject *obj, const char *key, JsonValue *default_value);
JsonValue* json_object_keys(const JsonObject *obj);   // returns array JsonValue
JsonValue* json_object_values(const JsonObject *obj); // returns array JsonValue
JsonValue* json_object_items(const JsonObject *obj);  // returns array of [key,value] arrays

#endif
