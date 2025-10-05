#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Forward declarations
static const char* parse_value(const char *s, JsonValue **out);
static void free_value(JsonValue *v);

static JsonValue* new_value(JsonType type) {
    JsonValue *v = malloc(sizeof(JsonValue));
    v->type = type;
    return v;
}

static const char* skip_ws(const char *s) {
    while (isspace((unsigned char)*s)) s++;
    return s;
}

static const char* parse_string(const char *s, char **out) {
    if (*s != '"') return NULL;
    s++;
    const char *start = s;
    while (*s && *s != '"') s++;
    size_t len = s - start;
    *out = malloc(len + 1);
    strncpy(*out, start, len);
    (*out)[len] = '\0';
    return (*s == '"') ? s + 1 : NULL;
}

static const char* parse_number(const char *s, double *out) {
    char *end;
    *out = strtod(s, &end);
    return end;
}

static const char* parse_array(const char *s, JsonValue **out) {
    if (*s != '[') return NULL;
    s = skip_ws(s + 1);
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length = 0;
    arr->items = NULL;

    if (*s == ']') {
        *out = new_value(JSON_ARRAY);
        (*out)->as.array = arr;
        return s + 1;
    }

    while (1) {
        arr->items = realloc(arr->items, (arr->length + 1) * sizeof(JsonValue*));
        s = parse_value(s, &arr->items[arr->length]);
        arr->length++;
        s = skip_ws(s);
        if (*s == ']') break;
        if (*s != ',') return NULL;
        s = skip_ws(s + 1);
    }

    *out = new_value(JSON_ARRAY);
    (*out)->as.array = arr;
    return s + 1;
}

static const char* parse_object(const char *s, JsonValue **out) {
    if (*s != '{') return NULL;
    s = skip_ws(s + 1);
    JsonObject *obj = malloc(sizeof(JsonObject));
    obj->head = NULL;
    JsonObjectEntry **current = &obj->head;

    if (*s == '}') {
        *out = new_value(JSON_OBJECT);
        (*out)->as.object = obj;
        return s + 1;
    }

    while (1) {
        char *key;
        s = parse_string(s, &key);
        if (!s) return NULL;
        s = skip_ws(s);
        if (*s != ':') return NULL;
        s = skip_ws(s + 1);

        JsonValue *val;
        s = parse_value(s, &val);

        JsonObjectEntry *entry = malloc(sizeof(JsonObjectEntry));
        entry->key = key;
        entry->value = val;
        entry->next = NULL;
        *current = entry;
        current = &entry->next;

        s = skip_ws(s);
        if (*s == '}') break;
        if (*s != ',') return NULL;
        s = skip_ws(s + 1);
    }

    *out = new_value(JSON_OBJECT);
    (*out)->as.object = obj;
    return s + 1;
}

static const char* parse_value(const char *s, JsonValue **out) {
    s = skip_ws(s);
    if (*s == '"') {
        char *str;
        s = parse_string(s, &str);
        *out = new_value(JSON_STRING);
        (*out)->as.string = str;
    } else if (*s == '{') {
        s = parse_object(s, out);
    } else if (*s == '[') {
        s = parse_array(s, out);
    } else if (strncmp(s, "true", 4) == 0) {
        *out = new_value(JSON_BOOL);
        (*out)->as.boolean = 1;
        s += 4;
    } else if (strncmp(s, "false", 5) == 0) {
        *out = new_value(JSON_BOOL);
        (*out)->as.boolean = 0;
        s += 5;
    } else if (strncmp(s, "null", 4) == 0) {
        *out = new_value(JSON_NULL);
        s += 4;
    } else {
        double num;
        s = parse_number(s, &num);
        *out = new_value(JSON_NUMBER);
        (*out)->as.number = num;
    }
    return s;
}

JsonValue* json_parse(const char *input) {
    JsonValue *root = NULL;
    parse_value(input, &root);
    return root;
}

// ---- stringify helpers ----
static void append_str(char **out, const char *s) {
    size_t old_len = *out ? strlen(*out) : 0;
    size_t add_len = strlen(s);
    *out = realloc(*out, old_len + add_len + 1);
    strcpy(*out + old_len, s);
}

static void stringify_value(const JsonValue *v, char **out) {
    char buf[64];
    switch (v->type) {
        case JSON_NULL: append_str(out, "null"); break;
        case JSON_BOOL: append_str(out, v->as.boolean ? "true" : "false"); break;
        case JSON_NUMBER:
            snprintf(buf, sizeof(buf), "%g", v->as.number);
            append_str(out, buf); break;
        case JSON_STRING:
            append_str(out, "\""); append_str(out, v->as.string); append_str(out, "\""); break;
        case JSON_ARRAY: {
            append_str(out, "[");
            for (size_t i=0; i<v->as.array->length; i++) {
                if (i>0) append_str(out, ",");
                stringify_value(v->as.array->items[i], out);
            }
            append_str(out, "]");
            break;
        }
        case JSON_OBJECT: {
            append_str(out, "{");
            JsonObjectEntry *e = v->as.object->head;
            int first=1;
            while (e) {
                if (!first) append_str(out, ",");
                append_str(out, "\""); append_str(out, e->key); append_str(out, "\":");
                stringify_value(e->value, out);
                first=0;
                e=e->next;
            }
            append_str(out, "}");
            break;
        }
    }
}

char* json_stringify(const JsonValue *v) {
    char *out = calloc(1,1);
    stringify_value(v, &out);
    return out;
}

// pretty print
static void pretty_indent(char **out, int indent, int level) {
    for (int i=0; i<indent*level; i++) append_str(out, " ");
}

static void pretty_value(const JsonValue *v, char **out, int indent, int level) {
    char buf[64];
    switch (v->type) {
        case JSON_NULL: append_str(out, "null"); break;
        case JSON_BOOL: append_str(out, v->as.boolean ? "true" : "false"); break;
        case JSON_NUMBER:
            snprintf(buf, sizeof(buf), "%g", v->as.number); append_str(out, buf); break;
        case JSON_STRING:
            append_str(out, "\""); append_str(out, v->as.string); append_str(out, "\""); break;
        case JSON_ARRAY: {
            append_str(out, "[\n");
            for (size_t i=0; i<v->as.array->length; i++) {
                pretty_indent(out, indent, level+1);
                pretty_value(v->as.array->items[i], out, indent, level+1);
                if (i < v->as.array->length-1) append_str(out, ",");
                append_str(out, "\n");
            }
            pretty_indent(out, indent, level);
            append_str(out, "]");
            break;
        }
        case JSON_OBJECT: {
            append_str(out, "{\n");
            JsonObjectEntry *e = v->as.object->head;
            int first=1;
            while (e) {
                if (!first) append_str(out, ",\n");
                pretty_indent(out, indent, level+1);
                append_str(out, "\""); append_str(out, e->key); append_str(out, "\": ");
                pretty_value(e->value, out, indent, level+1);
                first=0;
                e=e->next;
            }
            append_str(out, "\n");
            pretty_indent(out, indent, level);
            append_str(out, "}");
            break;
        }
    }
}

char* json_pretty_print(const JsonValue *v) {
    char *out = calloc(1,1);
    pretty_value(v, &out, 4, 0);
    return out;
}

// free
static void free_value(JsonValue *v) {
    if (!v) return;
    switch (v->type) {
        case JSON_STRING: free(v->as.string); break;
        case JSON_ARRAY:
            for (size_t i=0; i<v->as.array->length; i++) free_value(v->as.array->items[i]);
            free(v->as.array->items); free(v->as.array); break;
        case JSON_OBJECT: {
            JsonObjectEntry *e = v->as.object->head;
            while (e) {
                JsonObjectEntry *next = e->next;
                free(e->key);
                free_value(e->value);
                free(e);
                e=next;
            }
            free(v->as.object);
            break;
        }
        default: break;
    }
    free(v);
}
void json_free(JsonValue *value) { free_value(value); }

// ---- dict-like methods ----
static JsonValue* make_string(const char *s) {
    JsonValue *v = new_value(JSON_STRING);
    v->as.string = strdup(s);
    return v;
}

JsonValue* json_object_get(const JsonObject *obj, const char *key, JsonValue *default_value) {
    for (JsonObjectEntry *e = obj->head; e; e=e->next) {
        if (strcmp(e->key, key)==0) return e->value;
    }
    return default_value;
}

JsonValue* json_object_keys(const JsonObject *obj) {
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length=0; arr->items=NULL;
    for (JsonObjectEntry *e=obj->head; e; e=e->next) {
        arr->items = realloc(arr->items, (arr->length+1)*sizeof(JsonValue*));
        arr->items[arr->length++] = make_string(e->key);
    }
    JsonValue *v=new_value(JSON_ARRAY); v->as.array=arr; return v;
}

JsonValue* json_object_values(const JsonObject *obj) {
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length=0; arr->items=NULL;
    for (JsonObjectEntry *e=obj->head; e; e=e->next) {
        arr->items = realloc(arr->items, (arr->length+1)*sizeof(JsonValue*));
        arr->items[arr->length++] = e->value;
    }
    JsonValue *v=new_value(JSON_ARRAY); v->as.array=arr; return v;
}

JsonValue* json_object_items(const JsonObject *obj) {
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length=0; arr->items=NULL;
    for (JsonObjectEntry *e=obj->head; e; e=e->next) {
        JsonArray *pair = malloc(sizeof(JsonArray));
        pair->length=2;
        pair->items=malloc(2*sizeof(JsonValue*));
        pair->items[0]=make_string(e->key);
        pair->items[1]=e->value;
        JsonValue *pairVal=new_value(JSON_ARRAY);
        pairVal->as.array=pair;
        arr->items=realloc(arr->items, (arr->length+1)*sizeof(JsonValue*));
        arr->items[arr->length++]=pairVal;
    }
    JsonValue *v=new_value(JSON_ARRAY); v->as.array=arr; return v;
}
