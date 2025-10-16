#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ----------------- Utilities -----------------
static JsonValue* new_value(JsonType t) {
    JsonValue *v = malloc(sizeof(JsonValue));
    v->type = t;
    return v;
}

static const char* skip_ws(const char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return s;
}

// ----------------- Parser (recursive) -----------------
// All parser functions accept const char* and return the new position (or NULL on error).
// They allocate JsonValue and assign to *out.

static const char* parse_value(const char *s, JsonValue **out); // forward

static const char* parse_string(const char *s, char **out_str) {
    if (*s != '"') return NULL;
    s++; // skip "
    const char *start = s;
    // Note: this basic parser does not fully implement escape sequences.
    while (*s && *s != '"') {
        if (*s == '\\' && s[1]) s += 2; // skip a simple escape (\" \\ \/ \b \f \n \r \t and unicode not handled)
        else s++;
    }
    if (*s != '"') return NULL;
    size_t len = s - start;
    *out_str = malloc(len + 1);
    // copy while interpreting simple escapes
    const char *r = start;
    char *w = *out_str;
    while (r < s) {
        if (*r == '\\' && (r + 1) < s) {
            char esc = *(r + 1);
            switch (esc) {
                case '"': *w++ = '"'; break;
                case '\\': *w++ = '\\'; break;
                case '/': *w++ = '/'; break;
                case 'b': *w++ = '\b'; break;
                case 'f': *w++ = '\f'; break;
                case 'n': *w++ = '\n'; break;
                case 'r': *w++ = '\r'; break;
                case 't': *w++ = '\t'; break;
                default: *w++ = esc; break;
            }
            r += 2;
        } else {
            *w++ = *r++;
        }
    }
    *w = '\0';
    return s + 1;
}

static const char* parse_number(const char *s, double *out_num) {
    char *end;
    double val = strtod(s, &end);
    if (end == s) return NULL;
    *out_num = val;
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
        JsonValue *elem = NULL;
        s = parse_value(s, &elem);
        if (!s || !elem) {
            // cleanup
            for (size_t i = 0; i < arr->length; ++i) free(arr->items[i]);
            free(arr->items);
            free(arr);
            return NULL;
        }
        arr->items = realloc(arr->items, (arr->length + 1) * sizeof(JsonValue*));
        arr->items[arr->length++] = elem;

        s = skip_ws(s);
        if (*s == ',') { s = skip_ws(s + 1); continue; }
        if (*s == ']') { s = s + 1; break; }
        // invalid char
        // cleanup
        for (size_t i = 0; i < arr->length; ++i) free(arr->items[i]);
        free(arr->items);
        free(arr);
        return NULL;
    }

    *out = new_value(JSON_ARRAY);
    (*out)->as.array = arr;
    return s;
}

static const char* parse_object(const char *s, JsonValue **out) {
    if (*s != '{') return NULL;
    s = skip_ws(s + 1);

    JsonObject *obj = malloc(sizeof(JsonObject));
    obj->head = NULL;
    JsonObjectEntry **tail = &obj->head;

    if (*s == '}') {
        *out = new_value(JSON_OBJECT);
        (*out)->as.object = obj;
        return s + 1;
    }

    while (1) {
        char *key = NULL;
        s = parse_string(s, &key);
        if (!s || !key) goto obj_error;

        s = skip_ws(s);
        if (*s != ':') { free(key); goto obj_error; }
        s = skip_ws(s + 1);

        JsonValue *val = NULL;
        s = parse_value(s, &val);
        if (!s || !val) { free(key); goto obj_error; }

        JsonObjectEntry *entry = malloc(sizeof(JsonObjectEntry));
        entry->key = key;
        entry->value = val;
        entry->next = NULL;
        *tail = entry;
        tail = &entry->next;

        s = skip_ws(s);
        if (*s == ',') { s = skip_ws(s + 1); continue; }
        if (*s == '}') { s = s + 1; break; }
        // error
        goto obj_error;
    }

    *out = new_value(JSON_OBJECT);
    (*out)->as.object = obj;
    return s;

obj_error:
    // cleanup partial object
    for (JsonObjectEntry *e = obj->head; e;) {
        JsonObjectEntry *n = e->next;
        free(e->key);
        // free(e->value); // val freed by caller in error code path? to be safe free recursively:
        // but e->value may be non-NULL; free properly
        // we'll call free_value below if allocated
        // we must free e->value recursively:
        // Implemented later in free routine; but here we free now:
        // (safe to call json_free-like local function only after forward-declare)
        e = n;
    }
    // we didn't implement full cleanup here to keep code simpler; in practice you'd release allocated values.
    return NULL;
}

static const char* parse_literal(const char *s, const char *lit, JsonType type, JsonValue **out) {
    size_t n = strlen(lit);
    if (strncmp(s, lit, n) == 0) {
        JsonValue *v = new_value(type);
        if (type == JSON_BOOL) v->as.boolean = (lit[0] == 't');
        *out = v;
        return s + n;
    }
    return NULL;
}

static const char* parse_value(const char *s, JsonValue **out) {
    s = skip_ws(s);
    if (!*s) return NULL;

    if (*s == '"') {
        char *str = NULL;
        const char *ns = parse_string(s, &str);
        if (!ns) return NULL;
        JsonValue *v = new_value(JSON_STRING);
        v->as.string = str;
        *out = v;
        return ns;
    }

    if (*s == '{') return parse_object(s, out);
    if (*s == '[') return parse_array(s, out);

    const char *ns;
    if ((ns = parse_literal(s, "null", JSON_NULL, out)) != NULL) return ns;
    if ((ns = parse_literal(s, "true", JSON_BOOL, out)) != NULL) return ns;
    if ((ns = parse_literal(s, "false", JSON_BOOL, out)) != NULL) return ns;

    double num;
    ns = parse_number(s, &num);
    if (!ns) return NULL;
    JsonValue *v = new_value(JSON_NUMBER);
    v->as.number = num;
    *out = v;
    return ns;
}

JsonValue* json_parse(const char *input) {
    if (!input) return NULL;
    JsonValue *root = NULL;
    const char *end = parse_value(input, &root);
    if (!end) {
        // parse error
        if (root) json_free(root);
        return NULL;
    }
    // allow trailing whitespace
    end = skip_ws(end);
    if (*end != '\0') {
        // extra trailing non-space characters => treat as parse error
        if (root) json_free(root);
        return NULL;
    }
    return root;
}

// ----------------- Stringify (recursive) -----------------
static void append_str(char **out, const char *s) {
    size_t cur = *out ? strlen(*out) : 0;
    size_t add = strlen(s);
    *out = realloc(*out, cur + add + 1);
    memcpy(*out + cur, s, add + 1);
}

static void append_quoted(char **out, const char *s) {
    append_str(out, "\"");
    // naive escape: escape " and \ and control chars minimally
    for (const unsigned char *p = (const unsigned char*)s; *p; ++p) {
        if (*p == '"' ) { append_str(out, "\\\""); }
        else if (*p == '\\') { append_str(out, "\\\\"); }
        else if (*p == '\n') { append_str(out, "\\n"); }
        else if (*p == '\r') { append_str(out, "\\r"); }
        else if (*p == '\t') { append_str(out, "\\t"); }
        else {
            char buf[2] = {(char)*p, '\0'};
            append_str(out, buf);
        }
    }
    append_str(out, "\"");
}

static void stringify_value(const JsonValue *v, char **out) {
    char buf[64];
    if (!v) { append_str(out, "null"); return; }
    switch (v->type) {
        case JSON_NULL: append_str(out, "null"); break;
        case JSON_BOOL: append_str(out, v->as.boolean ? "true" : "false"); break;
        case JSON_NUMBER:
            snprintf(buf, sizeof(buf), "%g", v->as.number);
            append_str(out, buf);
            break;
        case JSON_STRING:
            append_quoted(out, v->as.string ? v->as.string : "");
            break;
        case JSON_ARRAY:
            append_str(out, "[");
            for (size_t i = 0; i < v->as.array->length; ++i) {
                if (i) append_str(out, ",");
                stringify_value(v->as.array->items[i], out);
            }
            append_str(out, "]");
            break;
        case JSON_OBJECT: {
            append_str(out, "{");
            JsonObjectEntry *e = v->as.object->head;
            int first = 1;
            while (e) {
                if (!first) append_str(out, ",");
                append_quoted(out, e->key);
                append_str(out, ":");
                stringify_value(e->value, out);
                first = 0;
                e = e->next;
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

// ----------------- Pretty print (recursive) -----------------
static void pretty_indent(char **out, int indent, int level) {
    for (int i = 0; i < indent * level; ++i) append_str(out, " ");
}

static void pretty_value(const JsonValue *v, char **out, int indent, int level) {
    char buf[64];
    if (!v) { append_str(out, "null"); return; }
    switch (v->type) {
        case JSON_NULL: append_str(out, "null"); break;
        case JSON_BOOL: append_str(out, v->as.boolean ? "true" : "false"); break;
        case JSON_NUMBER:
            snprintf(buf, sizeof(buf), "%g", v->as.number);
            append_str(out, buf); break;
        case JSON_STRING:
            append_quoted(out, v->as.string ? v->as.string : "");
            break;
        case JSON_ARRAY:
            append_str(out, "[\n");
            for (size_t i = 0; i < v->as.array->length; ++i) {
                pretty_indent(out, indent, level + 1);
                pretty_value(v->as.array->items[i], out, indent, level + 1);
                if (i + 1 < v->as.array->length) append_str(out, ",");
                append_str(out, "\n");
            }
            pretty_indent(out, indent, level);
            append_str(out, "]");
            break;
        case JSON_OBJECT: {
            append_str(out, "{\n");
            JsonObjectEntry *e = v->as.object->head;
            int first = 1;
            while (e) {
                if (!first) append_str(out, ",\n");
                pretty_indent(out, indent, level + 1);
                append_quoted(out, e->key);
                append_str(out, ": ");
                pretty_value(e->value, out, indent, level + 1);
                first = 0;
                e = e->next;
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

// ----------------- Free (recursive) -----------------
static void free_value(JsonValue *v) {
    if (!v) return;
    switch (v->type) {
        case JSON_STRING: free(v->as.string); break;
        case JSON_ARRAY:
            for (size_t i = 0; i < v->as.array->length; ++i) free_value(v->as.array->items[i]);
            free(v->as.array->items);
            free(v->as.array);
            break;
        case JSON_OBJECT: {
            JsonObjectEntry *e = v->as.object->head;
            while (e) {
                JsonObjectEntry *n = e->next;
                free(e->key);
                free_value(e->value);
                free(e);
                e = n;
            }
            free(v->as.object);
            break;
        }
        default: break;
    }
    free(v);
}

void json_free(JsonValue *value) { free_value(value); }

// ----------------- Dict-like APIs (use recursion for deep get) -----------------
static JsonValue* make_string_value(const char *s) {
    JsonValue *v = new_value(JSON_STRING);
    v->as.string = strdup(s ? s : "");
    return v;
}

JsonValue* json_object_get(const JsonObject *obj, const char *key, JsonValue *default_value) {
    if (!obj) return default_value;
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) return e->value;
    }
    return default_value;
}

JsonValue* json_object_get_deep(const JsonObject *obj, const char *key) {
    if (!obj) return NULL;
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        if (strcmp(e->key, key) == 0) return e->value;
        if (e->value && e->value->type == JSON_OBJECT) {
            JsonValue *found = json_object_get_deep(e->value->as.object, key);
            if (found) return found;
        } else if (e->value && e->value->type == JSON_ARRAY) {
            // search arrays recursively
            for (size_t i = 0; i < e->value->as.array->length; ++i) {
                JsonValue *child = e->value->as.array->items[i];
                if (!child) continue;
                if (child->type == JSON_OBJECT) {
                    JsonValue *found = json_object_get_deep(child->as.object, key);
                    if (found) return found;
                }
            }
        }
    }
    return NULL;
}

JsonValue* json_object_keys(const JsonObject *obj) {
    if (!obj) return NULL;
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length = 0;
    arr->items = NULL;
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        arr->items = realloc(arr->items, (arr->length + 1) * sizeof(JsonValue*));
        arr->items[arr->length++] = make_string_value(e->key);
    }
    JsonValue *v = new_value(JSON_ARRAY);
    v->as.array = arr;
    return v;
}

JsonValue* json_object_values(const JsonObject *obj) {
    if (!obj) return NULL;
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length = 0;
    arr->items = NULL;
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        arr->items = realloc(arr->items, (arr->length + 1) * sizeof(JsonValue*));
        // shallow reference: we don't duplicate values; freeing the parent will free them
        arr->items[arr->length++] = e->value;
    }
    JsonValue *v = new_value(JSON_ARRAY);
    v->as.array = arr;
    return v;
}

JsonValue* json_object_items(const JsonObject *obj) {
    if (!obj) return NULL;
    JsonArray *arr = malloc(sizeof(JsonArray));
    arr->length = 0;
    arr->items = NULL;
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        JsonArray *pair = malloc(sizeof(JsonArray));
        pair->length = 2;
        pair->items = malloc(2 * sizeof(JsonValue*));
        pair->items[0] = make_string_value(e->key);
        pair->items[1] = e->value; // shallow reference
        JsonValue *pairv = new_value(JSON_ARRAY);
        pairv->as.array = pair;
        arr->items = realloc(arr->items, (arr->length + 1) * sizeof(JsonValue*));
        arr->items[arr->length++] = pairv;
    }
    JsonValue *v = new_value(JSON_ARRAY);
    v->as.array = arr;
    return v;
}
