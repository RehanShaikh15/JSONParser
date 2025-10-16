#include "model.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* ---------- helpers ---------- */
static JsonValue* new_value(JsonType t) {
    JsonValue *v = malloc(sizeof(JsonValue));
    v->type = t;
    return v;
}
static JsonValue* new_string_val(char *s) {
    JsonValue *v = new_value(JSON_STRING);
    v->as.string = s;
    return v;
}
static JsonValue* new_number_val(double n) {
    JsonValue *v = new_value(JSON_NUMBER);
    v->as.number = n;
    return v;
}
static JsonValue* new_bool_val(int b) {
    JsonValue *v = new_value(JSON_BOOL);
    v->as.boolean = b;
    return v;
}
static JsonValue* new_null_val(void) {
    return new_value(JSON_NULL);
}
static JsonValue* new_array_val(void) {
    JsonValue *v = new_value(JSON_ARRAY);
    v->as.array = malloc(sizeof(JsonArray));
    v->as.array->length = 0;
    v->as.array->items = NULL;
    return v;
}
static JsonValue* new_object_val(void) {
    JsonValue *v = new_value(JSON_OBJECT);
    v->as.object = malloc(sizeof(JsonObject));
    v->as.object->head = NULL;
    return v;
}

/* ---------- Token stream wrapper (peek support with ownership) ---------- */
typedef struct {
    Tokenizer tk;
    Token  peeked;
    int    has_peek;
} TokenStream;

static void ts_init(TokenStream *ts, const char *input) {
    tokenizer_init(&ts->tk, input);
    ts->has_peek = 0;
    ts->peeked.type = T_EOF;
    ts->peeked.lexeme = NULL;
}

static Token ts_next(TokenStream *ts) {
    if (ts->has_peek) {
        Token t = ts->peeked;
        ts->has_peek = 0;
        ts->peeked.lexeme = NULL; // ownership moved
        return t;
    }
    return tokenizer_next(&ts->tk);
}
static Token ts_peek(TokenStream *ts) {
    if (!ts->has_peek) {
        ts->peeked = tokenizer_next(&ts->tk);
        ts->has_peek = 1;
    }
    return ts->peeked;
}
static void ts_discard_peek(TokenStream *ts) {
    if (ts->has_peek) {
        token_free(ts->peeked);
        ts->has_peek = 0;
    }
}

/* ---------- Forward declarations for recursive parser ---------- */
static JsonValue* parse_value_ts(TokenStream *ts);
static JsonValue* parse_object_ts(TokenStream *ts);
static JsonValue* parse_array_ts(TokenStream *ts);

/* ---------- Parser (recursive descent consuming tokens) ---------- */
static JsonValue* parse_array_ts(TokenStream *ts) {
    Token open = ts_next(ts);
    if (open.type != T_LBRACKET) { token_free(open); return NULL; }

    JsonValue *arrv = new_array_val();

    Token p = ts_peek(ts);
    if (p.type == T_RBRACKET) { ts_next(ts); token_free(p); return arrv; }

    while (1) {
        JsonValue *elem = parse_value_ts(ts);
        if (!elem) { json_free(arrv); return NULL; }
        arrv->as.array->items = realloc(arrv->as.array->items, (arrv->as.array->length + 1) * sizeof(JsonValue*));
        arrv->as.array->items[arrv->as.array->length++] = elem;

        Token next = ts_peek(ts);
        if (next.type == T_COMMA) { ts_next(ts); token_free(next); continue; }
        if (next.type == T_RBRACKET) { ts_next(ts); token_free(next); break; }
        token_free(next);
        json_free(arrv);
        return NULL;
    }
    return arrv;
}

static JsonValue* parse_object_ts(TokenStream *ts) {
    Token open = ts_next(ts);
    if (open.type != T_LBRACE) { token_free(open); return NULL; }

    JsonValue *objv = new_object_val();

    Token p = ts_peek(ts);
    if (p.type == T_RBRACE) { ts_next(ts); token_free(p); return objv; }

    while (1) {
        Token keyTok = ts_next(ts);
        if (keyTok.type != T_STRING) {
            token_free(keyTok);
            json_free(objv);
            return NULL;
        }
        char *key = keyTok.lexeme; // take ownership
        keyTok.lexeme = NULL; token_free(keyTok);

        Token colon = ts_next(ts);
        if (colon.type != T_COLON) { token_free(colon); free(key); json_free(objv); return NULL; }
        token_free(colon);

        JsonValue *val = parse_value_ts(ts);
        if (!val) { free(key); json_free(objv); return NULL; }

        JsonObjectEntry *entry = malloc(sizeof(JsonObjectEntry));
        entry->key = key;
        entry->value = val;
        entry->next = objv->as.object->head;
        objv->as.object->head = entry;

        Token next = ts_peek(ts);
        if (next.type == T_COMMA) { ts_next(ts); token_free(next); continue; }
        if (next.type == T_RBRACE) { ts_next(ts); token_free(next); break; }
        token_free(next);
        json_free(objv);
        return NULL;
    }

    return objv;
}

static JsonValue* parse_value_ts(TokenStream *ts) {
    Token p = ts_peek(ts);
    if (p.type == T_STRING) {
        Token t = ts_next(ts);
        JsonValue *v = new_string_val(t.lexeme); // take ownership
        t.lexeme = NULL;
        token_free(t);
        return v;
    }
    if (p.type == T_NUMBER) {
        Token t = ts_next(ts);
        double num = atof(t.lexeme);
        token_free(t);
        return new_number_val(num);
    }
    if (p.type == T_TRUE) { ts_next(ts); return new_bool_val(1); }
    if (p.type == T_FALSE) { ts_next(ts); return new_bool_val(0); }
    if (p.type == T_NULL) { ts_next(ts); return new_null_val(); }
    if (p.type == T_LBRACE) return parse_object_ts(ts);
    if (p.type == T_LBRACKET) return parse_array_ts(ts);
    if (p.type == T_ERROR) { Token t = ts_next(ts); token_free(t); return NULL; }
    return NULL;
}

JsonValue* json_parse(const char *input) {
    TokenStream ts;
    ts_init(&ts, input);
    JsonValue *root = parse_value_ts(&ts);
    Token rem = ts_peek(&ts);
    if (rem.type != T_EOF) { ts_discard_peek(&ts); if (root) { json_free(root); } return NULL; }
    ts_discard_peek(&ts);
    return root;
}

/* ---------- Stringify (compact) ---------- */
static void append(char **buf, size_t *cap, size_t *len, const char *s) {
    size_t need = strlen(s);
    if (*len + need + 1 > *cap) {
        *cap = (*cap + need + 128) * 2;
        *buf = realloc(*buf, *cap);
    }
    memcpy(*buf + *len, s, need);
    *len += need;
    (*buf)[*len] = '\0';
}
static void append_quoted(char **buf, size_t *cap, size_t *len, const char *s) {
    append(buf, cap, len, "\"");
    // naive escape
    for (const unsigned char *p = (const unsigned char*)s; *p; ++p) {
        if (*p == '"') append(buf, cap, len, "\\\"");
        else if (*p == '\\') append(buf, cap, len, "\\\\");
        else if (*p == '\n') append(buf, cap, len, "\\n");
        else if (*p == '\r') append(buf, cap, len, "\\r");
        else if (*p == '\t') append(buf, cap, len, "\\t");
        else {
            char tmp[2] = {(char)*p, 0};
            append(buf, cap, len, tmp);
        }
    }
    append(buf, cap, len, "\"");
}

static void stringify_internal(const JsonValue *v, char **buf, size_t *cap, size_t *len) {
    char tmp[64];
    if (!v) { append(buf, cap, len, "null"); return; }
    switch (v->type) {
        case JSON_NULL: append(buf, cap, len, "null"); break;
        case JSON_BOOL: append(buf, cap, len, v->as.boolean ? "true" : "false"); break;
        case JSON_NUMBER: snprintf(tmp, sizeof(tmp), "%g", v->as.number); append(buf, cap, len, tmp); break;
        case JSON_STRING: append_quoted(buf, cap, len, v->as.string ? v->as.string : ""); break;
        case JSON_ARRAY:
            append(buf, cap, len, "[");
            for (size_t i = 0; i < v->as.array->length; ++i) {
                if (i) append(buf, cap, len, ",");
                stringify_internal(v->as.array->items[i], buf, cap, len);
            }
            append(buf, cap, len, "]");
            break;
        case JSON_OBJECT: {
            append(buf, cap, len, "{");
            JsonObjectEntry *e = v->as.object->head;
            int first = 1;
            while (e) {
                if (!first) append(buf, cap, len, ",");
                append_quoted(buf, cap, len, e->key);
                append(buf, cap, len, ":");
                stringify_internal(e->value, buf, cap, len);
                first = 0;
                e = e->next;
            }
            append(buf, cap, len, "}");
            break;
        }
    }
}

char* json_stringify(const JsonValue *v) {
    size_t cap = 256, len = 0;
    char *buf = malloc(cap);
    buf[0] = '\0';
    stringify_internal(v, &buf, &cap, &len);
    return buf;
}

/* ---------- Pretty-print (recursive) ---------- */
static void indent_chars(char **buf, size_t *cap, size_t *len, int level) {
    for (int i = 0; i < level; ++i) append(buf, cap, len, "    ");
}

static void pretty_internal(const JsonValue *v, char **buf, size_t *cap, size_t *len, int level) {
    char tmp[64];
    if (!v) { append(buf, cap, len, "null"); return; }
    switch (v->type) {
        case JSON_NULL: append(buf, cap, len, "null"); break;
        case JSON_BOOL: append(buf, cap, len, v->as.boolean ? "true" : "false"); break;
        case JSON_NUMBER: snprintf(tmp, sizeof(tmp), "%g", v->as.number); append(buf, cap, len, tmp); break;
        case JSON_STRING: append_quoted(buf, cap, len, v->as.string ? v->as.string : ""); break;
        case JSON_ARRAY:
            append(buf, cap, len, "[\n");
            for (size_t i = 0; i < v->as.array->length; ++i) {
                indent_chars(buf, cap, len, level + 1);
                pretty_internal(v->as.array->items[i], buf, cap, len, level + 1);
                if (i + 1 < v->as.array->length) append(buf, cap, len, ",");
                append(buf, cap, len, "\n");
            }
            indent_chars(buf, cap, len, level);
            append(buf, cap, len, "]");
            break;
        case JSON_OBJECT: {
            append(buf, cap, len, "{\n");
            JsonObjectEntry *e = v->as.object->head;
            int first = 1;
            while (e) {
                if (!first) append(buf, cap, len, ",\n");
                indent_chars(buf, cap, len, level + 1);
                append_quoted(buf, cap, len, e->key);
                append(buf, cap, len, ": ");
                pretty_internal(e->value, buf, cap, len, level + 1);
                first = 0;
                e = e->next;
            }
            append(buf, cap, len, "\n");
            indent_chars(buf, cap, len, level);
            append(buf, cap, len, "}");
            break;
        }
    }
}

char* json_pretty_print(const JsonValue *v) {
    size_t cap = 256, len = 0;
    char *buf = malloc(cap);
    buf[0] = '\0';
    pretty_internal(v, &buf, &cap, &len, 0);
    return buf;
}

/* ---------- Free (recursive) ---------- */
void json_free(JsonValue *v) {
    if (!v) return;
    switch (v->type) {
        case JSON_STRING: free(v->as.string); break;
        case JSON_ARRAY:
            for (size_t i = 0; i < v->as.array->length; ++i) json_free(v->as.array->items[i]);
            free(v->as.array->items);
            free(v->as.array);
            break;
        case JSON_OBJECT: {
            JsonObjectEntry *e = v->as.object->head;
            while (e) {
                JsonObjectEntry *n = e->next;
                free(e->key);
                json_free(e->value);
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

/* ---------- Dict-like helpers ---------- */
static JsonValue* make_string_copy(const char *s) {
    return new_string_val(s ? strdup(s) : strdup(""));
}

JsonValue* json_object_keys(const JsonObject *obj) {
    if (!obj) return NULL;
    JsonValue *arrv = new_array_val();
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        arrv->as.array->items = realloc(arrv->as.array->items, (arrv->as.array->length + 1) * sizeof(JsonValue*));
        arrv->as.array->items[arrv->as.array->length++] = make_string_copy(e->key);
    }
    return arrv;
}

JsonValue* json_object_values(const JsonObject *obj) {
    if (!obj) return NULL;
    JsonValue *arrv = new_array_val();
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        arrv->as.array->items = realloc(arrv->as.array->items, (arrv->as.array->length + 1) * sizeof(JsonValue*));
        arrv->as.array->items[arrv->as.array->length++] = e->value; // shallow reference
    }
    return arrv;
}

JsonValue* json_object_items(const JsonObject *obj) {
    if (!obj) return NULL;
    JsonValue *arrv = new_array_val();
    for (JsonObjectEntry *e = obj->head; e; e = e->next) {
        JsonValue *pair = new_array_val();
        pair->as.array->items = malloc(2 * sizeof(JsonValue*));
        pair->as.array->items[0] = make_string_copy(e->key);
        pair->as.array->items[1] = e->value; // shallow
        pair->as.array->length = 2;
        arrv->as.array->items = realloc(arrv->as.array->items, (arrv->as.array->length + 1) * sizeof(JsonValue*));
        arrv->as.array->items[arrv->as.array->length++] = pair;
    }
    return arrv;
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
            JsonValue *f = json_object_get_deep(e->value->as.object, key);
            if (f) return f;
        } else if (e->value && e->value->type == JSON_ARRAY) {
            for (size_t i = 0; i < e->value->as.array->length; ++i) {
                JsonValue *child = e->value->as.array->items[i];
                if (!child) continue;
                if (child->type == JSON_OBJECT) {
                    JsonValue *f = json_object_get_deep(child->as.object, key);
                    if (f) return f;
                }
            }
        }
    }
    return NULL;
}
