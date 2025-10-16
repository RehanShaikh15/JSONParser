#ifndef MODEL_H
#define MODEL_H

#include <stddef.h>

// JSON types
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

struct JsonArray {
    size_t length;
    JsonValue **items;
};

typedef struct JsonObjectEntry {
    char *key;
    JsonValue *value;
    struct JsonObjectEntry *next;
} JsonObjectEntry;

struct JsonObject {
    JsonObjectEntry *head;
};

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

// Parse / stringify / pretty-print / free
JsonValue* json_parse(const char *input);                  // returns root or NULL on parse error
char* json_stringify(const JsonValue *v);                  // compact JSON (heap string)
char* json_pretty_print(const JsonValue *v);               // pretty JSON (heap string)
void json_free(JsonValue *v);

// Dict-like APIs (return JsonValue* of type JSON_ARRAY for keys/values/items)
JsonValue* json_object_keys(const JsonObject *obj);        // ["k1","k2"...]
JsonValue* json_object_values(const JsonObject *obj);      // [v1,v2,...] (shallow references)
JsonValue* json_object_items(const JsonObject *obj);       // [[k1,v1],[k2,v2],...]
JsonValue* json_object_get(const JsonObject *obj, const char *key, JsonValue *default_value); // shallow
JsonValue* json_object_get_deep(const JsonObject *obj, const char *key); // recursive search for first matching key

#endif
