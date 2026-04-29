/*
  Copyright (c) 2009-2017 Dave Gamble and cJSON contributors
  
  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  THE SOFTWARE.
*/

/* Enable POSIX functions like strdup and strcasecmp */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <limits.h>
#include <ctype.h>
#include <float.h>

#include "cJSON.h"

#define true ((cJSON_bool)1)
#define false ((cJSON_bool)0)

#ifndef isinf
#define isinf(d) (isnan((d - d)) && !isnan(d))
#endif
#ifndef isnan
#define isnan(d) (d != d)
#endif

#ifndef NAN
#ifdef _WIN32
#define NAN sqrt(-1.0)
#else
#define NAN 0.0/0.0
#endif
#endif

typedef struct {
    const unsigned char *json;
    size_t position;
} error;
static error global_error = { NULL, 0 };

static void *(*cJSON_malloc_fn)(size_t sz) = malloc;
static void (*cJSON_free_fn)(void *ptr) = free;

CJSON_PUBLIC(const char *) cJSON_GetErrorPtr(void) {
    return (const char*)(global_error.json + global_error.position);
}

CJSON_PUBLIC(char *) cJSON_GetStringValue(const cJSON * const item) {
    if (!cJSON_IsString(item)) return NULL;
    return item->valuestring;
}

CJSON_PUBLIC(double) cJSON_GetNumberValue(const cJSON * const item) {
    if (!cJSON_IsNumber(item)) return (double)NAN;
    return item->valuedouble;
}

CJSON_PUBLIC(const char*) cJSON_Version(void) {
    static char version[15];
    sprintf(version, "%i.%i.%i", CJSON_VERSION_MAJOR, CJSON_VERSION_MINOR, CJSON_VERSION_PATCH);
    return version;
}

CJSON_PUBLIC(void) cJSON_InitHooks(cJSON_Hooks* hooks) {
    if (hooks == NULL) {
        cJSON_malloc_fn = malloc;
        cJSON_free_fn = free;
        return;
    }
    cJSON_malloc_fn = (hooks->malloc_fn) ? hooks->malloc_fn : malloc;
    cJSON_free_fn = (hooks->free_fn) ? hooks->free_fn : free;
}

CJSON_PUBLIC(void *) cJSON_malloc(size_t size) {
    return cJSON_malloc_fn(size);
}

CJSON_PUBLIC(void) cJSON_free(void *object) {
    cJSON_free_fn(object);
}

static cJSON *cJSON_New_Item(void) {
    cJSON* node = (cJSON*)cJSON_malloc_fn(sizeof(cJSON));
    if (node) memset(node, 0, sizeof(cJSON));
    return node;
}

CJSON_PUBLIC(void) cJSON_Delete(cJSON *item) {
    cJSON *next = NULL;
    while (item != NULL) {
        next = item->next;
        if (!(item->type & cJSON_IsReference) && (item->child != NULL))
            cJSON_Delete(item->child);
        if (!(item->type & cJSON_IsReference) && (item->valuestring != NULL))
            cJSON_free_fn(item->valuestring);
        if (!(item->type & cJSON_StringIsConst) && (item->string != NULL))
            cJSON_free_fn(item->string);
        cJSON_free_fn(item);
        item = next;
    }
}

/* Type check functions */
CJSON_PUBLIC(cJSON_bool) cJSON_IsInvalid(const cJSON * const item) {
    return (item == NULL) || ((item->type & 0xFF) == cJSON_Invalid);
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsFalse(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_False;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsTrue(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_True;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsBool(const cJSON * const item) {
    return (item == NULL) ? false : ((item->type & (cJSON_True | cJSON_False)) != 0);
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsNull(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_NULL;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsNumber(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Number;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsString(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_String;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsArray(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Array;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsObject(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Object;
}
CJSON_PUBLIC(cJSON_bool) cJSON_IsRaw(const cJSON * const item) {
    return (item == NULL) ? false : (item->type & 0xFF) == cJSON_Raw;
}

/* Parsing helpers */
static const unsigned char *skip_whitespace(const unsigned char *in) {
    while (in && *in && (*in <= 32)) in++;
    return in;
}

static const unsigned char *parse_string(cJSON *item, const unsigned char *str) {
    const unsigned char *ptr = str + 1;
    const unsigned char *end_ptr = ptr;
    size_t len = 0;
    char *out;

    if (*str != '\"') return NULL;

    while (*end_ptr != '\"' && *end_ptr) {
        if (*end_ptr++ == '\\') end_ptr++;
    }

    len = (size_t)(end_ptr - ptr);
    out = (char*)cJSON_malloc_fn(len + 1);
    if (!out) return NULL;

    end_ptr = ptr;
    char *out_ptr = out;
    while (*end_ptr != '\"' && *end_ptr) {
        if (*end_ptr != '\\') {
            *out_ptr++ = (char)*end_ptr++;
        } else {
            end_ptr++;
            switch (*end_ptr) {
                case 'b': *out_ptr++ = '\b'; break;
                case 'f': *out_ptr++ = '\f'; break;
                case 'n': *out_ptr++ = '\n'; break;
                case 'r': *out_ptr++ = '\r'; break;
                case 't': *out_ptr++ = '\t'; break;
                case '\"': case '\\': case '/': *out_ptr++ = (char)*end_ptr; break;
                case 'u': /* Skip unicode for simplicity */
                    end_ptr += 4;
                    *out_ptr++ = '?';
                    break;
                default: end_ptr--; break;
            }
            end_ptr++;
        }
    }
    *out_ptr = '\0';

    item->valuestring = out;
    item->type = cJSON_String;

    if (*end_ptr == '\"') end_ptr++;
    return end_ptr;
}

static const unsigned char *parse_number(cJSON *item, const unsigned char *num) {
    double n = 0, sign = 1, scale = 0;
    int subscale = 0, signsubscale = 1;

    if (*num == '-') { sign = -1; num++; }
    if (*num == '0') num++;
    if (*num >= '1' && *num <= '9') {
        do { n = (n * 10.0) + (*num++ - '0'); } while (*num >= '0' && *num <= '9');
    }
    if (*num == '.' && num[1] >= '0' && num[1] <= '9') {
        num++;
        do { n = (n * 10.0) + (*num++ - '0'); scale--; } while (*num >= '0' && *num <= '9');
    }
    if (*num == 'e' || *num == 'E') {
        num++;
        if (*num == '+') num++;
        else if (*num == '-') { signsubscale = -1; num++; }
        while (*num >= '0' && *num <= '9') subscale = (subscale * 10) + (*num++ - '0');
    }

    n = sign * n * pow(10.0, (scale + subscale * signsubscale));

    item->valuedouble = n;
    item->valueint = (int)n;
    item->type = cJSON_Number;
    return num;
}

static const unsigned char *parse_value(cJSON *item, const unsigned char *value);
static const unsigned char *parse_array(cJSON *item, const unsigned char *value);
static const unsigned char *parse_object(cJSON *item, const unsigned char *value);

static const unsigned char *parse_value(cJSON *item, const unsigned char *value) {
    if (!value) return NULL;
    if (!strncmp((const char*)value, "null", 4)) { item->type = cJSON_NULL; return value + 4; }
    if (!strncmp((const char*)value, "false", 5)) { item->type = cJSON_False; return value + 5; }
    if (!strncmp((const char*)value, "true", 4)) { item->type = cJSON_True; item->valueint = 1; return value + 4; }
    if (*value == '\"') return parse_string(item, value);
    if (*value == '-' || (*value >= '0' && *value <= '9')) return parse_number(item, value);
    if (*value == '[') return parse_array(item, value);
    if (*value == '{') return parse_object(item, value);
    return NULL;
}

static const unsigned char *parse_array(cJSON *item, const unsigned char *value) {
    cJSON *child = NULL;
    if (*value != '[') return NULL;
    item->type = cJSON_Array;
    value = skip_whitespace(value + 1);
    if (*value == ']') return value + 1;

    item->child = child = cJSON_New_Item();
    if (!child) return NULL;
    value = skip_whitespace(parse_value(child, skip_whitespace(value)));
    if (!value) return NULL;

    while (*value == ',') {
        cJSON *new_item = cJSON_New_Item();
        if (!new_item) return NULL;
        child->next = new_item;
        new_item->prev = child;
        child = new_item;
        value = skip_whitespace(parse_value(child, skip_whitespace(value + 1)));
        if (!value) return NULL;
    }

    if (*value == ']') return value + 1;
    return NULL;
}

static const unsigned char *parse_object(cJSON *item, const unsigned char *value) {
    cJSON *child = NULL;
    if (*value != '{') return NULL;
    item->type = cJSON_Object;
    value = skip_whitespace(value + 1);
    if (*value == '}') return value + 1;

    item->child = child = cJSON_New_Item();
    if (!child) return NULL;
    value = skip_whitespace(parse_string(child, skip_whitespace(value)));
    if (!value) return NULL;
    child->string = child->valuestring;
    child->valuestring = NULL;
    if (*value != ':') return NULL;
    value = skip_whitespace(parse_value(child, skip_whitespace(value + 1)));
    if (!value) return NULL;

    while (*value == ',') {
        cJSON *new_item = cJSON_New_Item();
        if (!new_item) return NULL;
        child->next = new_item;
        new_item->prev = child;
        child = new_item;
        value = skip_whitespace(parse_string(child, skip_whitespace(value + 1)));
        if (!value) return NULL;
        child->string = child->valuestring;
        child->valuestring = NULL;
        if (*value != ':') return NULL;
        value = skip_whitespace(parse_value(child, skip_whitespace(value + 1)));
        if (!value) return NULL;
    }

    if (*value == '}') return value + 1;
    return NULL;
}

CJSON_PUBLIC(cJSON *) cJSON_Parse(const char *value) {
    return cJSON_ParseWithOpts(value, 0, 0);
}

CJSON_PUBLIC(cJSON *) cJSON_ParseWithLength(const char *value, size_t buffer_length) {
    (void)buffer_length;
    return cJSON_Parse(value);
}

CJSON_PUBLIC(cJSON *) cJSON_ParseWithOpts(const char *value, const char **return_parse_end, cJSON_bool require_null_terminated) {
    const unsigned char *end = NULL;
    cJSON *c = cJSON_New_Item();
    (void)require_null_terminated;

    if (!c) return NULL;
    end = parse_value(c, skip_whitespace((const unsigned char*)value));
    if (!end) { cJSON_Delete(c); return NULL; }
    if (return_parse_end) *return_parse_end = (const char*)end;
    return c;
}

CJSON_PUBLIC(cJSON *) cJSON_ParseWithLengthOpts(const char *value, size_t buffer_length, const char **return_parse_end, cJSON_bool require_null_terminated) {
    (void)buffer_length;
    return cJSON_ParseWithOpts(value, return_parse_end, require_null_terminated);
}

/* Printing helpers */
static char *print_number(const cJSON *item) {
    char *str = (char*)cJSON_malloc_fn(64);
    if (!str) return NULL;
    
    double d = item->valuedouble;
    if (d == 0) {
        strcpy(str, "0");
    } else if (fabs(((double)item->valueint) - d) <= DBL_EPSILON && d <= INT_MAX && d >= INT_MIN) {
        sprintf(str, "%d", item->valueint);
    } else {
        sprintf(str, "%g", d);
    }
    return str;
}

static char *print_string(const char *str) {
    const char *ptr;
    char *out, *out_ptr;
    size_t len = 0;

    if (!str) {
        out = (char*)cJSON_malloc_fn(3);
        if (out) strcpy(out, "\"\"");
        return out;
    }

    for (ptr = str; *ptr; ptr++) {
        len++;
        if (*ptr == '\"' || *ptr == '\\' || *ptr == '\b' || *ptr == '\f' ||
            *ptr == '\n' || *ptr == '\r' || *ptr == '\t') len++;
    }

    out = (char*)cJSON_malloc_fn(len + 3);
    if (!out) return NULL;

    out_ptr = out;
    *out_ptr++ = '\"';
    for (ptr = str; *ptr; ptr++) {
        if (*ptr == '\"') { *out_ptr++ = '\\'; *out_ptr++ = '\"'; }
        else if (*ptr == '\\') { *out_ptr++ = '\\'; *out_ptr++ = '\\'; }
        else if (*ptr == '\b') { *out_ptr++ = '\\'; *out_ptr++ = 'b'; }
        else if (*ptr == '\f') { *out_ptr++ = '\\'; *out_ptr++ = 'f'; }
        else if (*ptr == '\n') { *out_ptr++ = '\\'; *out_ptr++ = 'n'; }
        else if (*ptr == '\r') { *out_ptr++ = '\\'; *out_ptr++ = 'r'; }
        else if (*ptr == '\t') { *out_ptr++ = '\\'; *out_ptr++ = 't'; }
        else *out_ptr++ = *ptr;
    }
    *out_ptr++ = '\"';
    *out_ptr = '\0';
    return out;
}

static char *print_value(const cJSON *item, int depth, int fmt);
static char *print_array(const cJSON *item, int depth, int fmt);
static char *print_object(const cJSON *item, int depth, int fmt);

static char *print_value(const cJSON *item, int depth, int fmt) {
    char *out = NULL;
    if (!item) return NULL;
    switch ((item->type) & 0xFF) {
        case cJSON_NULL: out = (char*)cJSON_malloc_fn(5); if (out) strcpy(out, "null"); break;
        case cJSON_False: out = (char*)cJSON_malloc_fn(6); if (out) strcpy(out, "false"); break;
        case cJSON_True: out = (char*)cJSON_malloc_fn(5); if (out) strcpy(out, "true"); break;
        case cJSON_Number: out = print_number(item); break;
        case cJSON_Raw: 
            if (item->valuestring) {
                size_t len = strlen(item->valuestring) + 1;
                out = (char*)cJSON_malloc_fn(len);
                if (out) strcpy(out, item->valuestring);
            }
            break;
        case cJSON_String: out = print_string(item->valuestring); break;
        case cJSON_Array: out = print_array(item, depth, fmt); break;
        case cJSON_Object: out = print_object(item, depth, fmt); break;
    }
    return out;
}

static char *print_array(const cJSON *item, int depth, int fmt) {
    char **entries = NULL;
    char *out = NULL, *ptr;
    size_t len = 5;
    int numentries = 0, i = 0;
    cJSON *child = item->child;
    
    while (child) { numentries++; child = child->next; }
    if (!numentries) {
        out = (char*)cJSON_malloc_fn(3);
        if (out) strcpy(out, "[]");
        return out;
    }

    entries = (char**)cJSON_malloc_fn(numentries * sizeof(char*));
    if (!entries) return NULL;
    memset(entries, 0, numentries * sizeof(char*));

    child = item->child;
    while (child && i < numentries) {
        entries[i] = print_value(child, depth + 1, fmt);
        if (entries[i]) len += strlen(entries[i]) + 2 + (fmt ? 1 : 0);
        i++;
        child = child->next;
    }

    out = (char*)cJSON_malloc_fn(len);
    if (!out) {
        for (i = 0; i < numentries; i++) if (entries[i]) cJSON_free_fn(entries[i]);
        cJSON_free_fn(entries);
        return NULL;
    }

    *out = '[';
    ptr = out + 1;
    for (i = 0; i < numentries; i++) {
        if (entries[i]) {
            size_t slen = strlen(entries[i]);
            memcpy(ptr, entries[i], slen);
            ptr += slen;
            if (i != numentries - 1) { *ptr++ = ','; if (fmt) *ptr++ = ' '; }
            cJSON_free_fn(entries[i]);
        }
    }
    *ptr++ = ']';
    *ptr = '\0';
    cJSON_free_fn(entries);
    return out;
}

static char *print_object(const cJSON *item, int depth, int fmt) {
    char **entries = NULL, **names = NULL;
    char *out = NULL, *ptr;
    size_t len = 7;
    int numentries = 0, i = 0;
    cJSON *child = item->child;
    
    while (child) { numentries++; child = child->next; }
    if (!numentries) {
        out = (char*)cJSON_malloc_fn(fmt ? (depth + 4) : 3);
        if (out) strcpy(out, "{}");
        return out;
    }

    entries = (char**)cJSON_malloc_fn(numentries * sizeof(char*));
    names = (char**)cJSON_malloc_fn(numentries * sizeof(char*));
    if (!entries || !names) {
        if (entries) cJSON_free_fn(entries);
        if (names) cJSON_free_fn(names);
        return NULL;
    }
    memset(entries, 0, numentries * sizeof(char*));
    memset(names, 0, numentries * sizeof(char*));

    child = item->child;
    while (child && i < numentries) {
        names[i] = print_string(child->string);
        entries[i] = print_value(child, depth + 1, fmt);
        if (names[i] && entries[i]) len += strlen(names[i]) + strlen(entries[i]) + 4 + (fmt ? (depth + 3) : 0);
        i++;
        child = child->next;
    }

    out = (char*)cJSON_malloc_fn(len);
    if (!out) {
        for (i = 0; i < numentries; i++) {
            if (names[i]) cJSON_free_fn(names[i]);
            if (entries[i]) cJSON_free_fn(entries[i]);
        }
        cJSON_free_fn(names);
        cJSON_free_fn(entries);
        return NULL;
    }

    *out = '{';
    ptr = out + 1;
    if (fmt) *ptr++ = '\n';
    for (i = 0; i < numentries; i++) {
        if (fmt) for (int j = 0; j <= depth; j++) *ptr++ = '\t';
        if (names[i]) {
            size_t nlen = strlen(names[i]);
            memcpy(ptr, names[i], nlen);
            ptr += nlen;
            cJSON_free_fn(names[i]);
        }
        *ptr++ = ':';
        if (fmt) *ptr++ = '\t';
        if (entries[i]) {
            size_t elen = strlen(entries[i]);
            memcpy(ptr, entries[i], elen);
            ptr += elen;
            cJSON_free_fn(entries[i]);
        }
        if (i != numentries - 1) *ptr++ = ',';
        if (fmt) *ptr++ = '\n';
    }
    if (fmt) for (int j = 0; j < depth; j++) *ptr++ = '\t';
    *ptr++ = '}';
    *ptr = '\0';
    cJSON_free_fn(names);
    cJSON_free_fn(entries);
    return out;
}

CJSON_PUBLIC(char *) cJSON_Print(const cJSON *item) {
    return print_value(item, 0, 1);
}

CJSON_PUBLIC(char *) cJSON_PrintUnformatted(const cJSON *item) {
    return print_value(item, 0, 0);
}

CJSON_PUBLIC(char *) cJSON_PrintBuffered(const cJSON *item, int prebuffer, cJSON_bool fmt) {
    (void)prebuffer;
    return print_value(item, 0, fmt);
}

CJSON_PUBLIC(cJSON_bool) cJSON_PrintPreallocated(cJSON *item, char *buffer, const int length, const cJSON_bool format) {
    char *out = print_value(item, 0, format);
    if (!out) return false;
    if ((int)strlen(out) >= length) { cJSON_free_fn(out); return false; }
    strcpy(buffer, out);
    cJSON_free_fn(out);
    return true;
}

/* Array/Object access */
CJSON_PUBLIC(int) cJSON_GetArraySize(const cJSON *array) {
    cJSON *child = NULL;
    int size = 0;
    if (array == NULL) return 0;
    child = array->child;
    while (child) { size++; child = child->next; }
    return size;
}

CJSON_PUBLIC(cJSON *) cJSON_GetArrayItem(const cJSON *array, int index) {
    cJSON *child = NULL;
    if (array == NULL || index < 0) return NULL;
    child = array->child;
    while (child && index > 0) { index--; child = child->next; }
    return child;
}

CJSON_PUBLIC(cJSON *) cJSON_GetObjectItem(const cJSON * const object, const char * const string) {
    cJSON *child = NULL;
    if (object == NULL || string == NULL) return NULL;
    child = object->child;
    while (child && child->string) {
        if (strcasecmp(child->string, string) == 0) return child;
        child = child->next;
    }
    return NULL;
}

CJSON_PUBLIC(cJSON *) cJSON_GetObjectItemCaseSensitive(const cJSON * const object, const char * const string) {
    cJSON *child = NULL;
    if (object == NULL || string == NULL) return NULL;
    child = object->child;
    while (child && child->string) {
        if (strcmp(child->string, string) == 0) return child;
        child = child->next;
    }
    return NULL;
}

CJSON_PUBLIC(cJSON_bool) cJSON_HasObjectItem(const cJSON *object, const char *string) {
    return cJSON_GetObjectItem(object, string) != NULL;
}

/* Create functions */
CJSON_PUBLIC(cJSON *) cJSON_CreateNull(void) {
    cJSON *item = cJSON_New_Item();
    if (item) item->type = cJSON_NULL;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateTrue(void) {
    cJSON *item = cJSON_New_Item();
    if (item) item->type = cJSON_True;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateFalse(void) {
    cJSON *item = cJSON_New_Item();
    if (item) item->type = cJSON_False;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateBool(cJSON_bool boolean) {
    cJSON *item = cJSON_New_Item();
    if (item) item->type = boolean ? cJSON_True : cJSON_False;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateNumber(double num) {
    cJSON *item = cJSON_New_Item();
    if (item) {
        item->type = cJSON_Number;
        item->valuedouble = num;
        item->valueint = (num >= INT_MAX) ? INT_MAX : ((num <= INT_MIN) ? INT_MIN : (int)num);
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateString(const char *string) {
    cJSON *item = cJSON_New_Item();
    if (item) {
        item->type = cJSON_String;
        item->valuestring = (string) ? strdup(string) : NULL;
        if (string && !item->valuestring) { cJSON_Delete(item); return NULL; }
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateRaw(const char *raw) {
    cJSON *item = cJSON_New_Item();
    if (item) {
        item->type = cJSON_Raw;
        item->valuestring = (raw) ? strdup(raw) : NULL;
        if (raw && !item->valuestring) { cJSON_Delete(item); return NULL; }
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateArray(void) {
    cJSON *item = cJSON_New_Item();
    if (item) item->type = cJSON_Array;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateObject(void) {
    cJSON *item = cJSON_New_Item();
    if (item) item->type = cJSON_Object;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateStringReference(const char *string) {
    cJSON *item = cJSON_New_Item();
    if (item) {
        item->type = cJSON_String | cJSON_IsReference;
        item->valuestring = (char*)string;
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateObjectReference(const cJSON *child) {
    cJSON *item = cJSON_New_Item();
    if (item) {
        item->type = cJSON_Object | cJSON_IsReference;
        item->child = (cJSON*)child;
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateArrayReference(const cJSON *child) {
    cJSON *item = cJSON_New_Item();
    if (item) {
        item->type = cJSON_Array | cJSON_IsReference;
        item->child = (cJSON*)child;
    }
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateIntArray(const int *numbers, int count) {
    cJSON *a = cJSON_CreateArray();
    if (a) for (int i = 0; i < count; i++) cJSON_AddItemToArray(a, cJSON_CreateNumber(numbers[i]));
    return a;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateFloatArray(const float *numbers, int count) {
    cJSON *a = cJSON_CreateArray();
    if (a) for (int i = 0; i < count; i++) cJSON_AddItemToArray(a, cJSON_CreateNumber((double)numbers[i]));
    return a;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateDoubleArray(const double *numbers, int count) {
    cJSON *a = cJSON_CreateArray();
    if (a) for (int i = 0; i < count; i++) cJSON_AddItemToArray(a, cJSON_CreateNumber(numbers[i]));
    return a;
}

CJSON_PUBLIC(cJSON *) cJSON_CreateStringArray(const char *const *strings, int count) {
    cJSON *a = cJSON_CreateArray();
    if (a) for (int i = 0; i < count; i++) cJSON_AddItemToArray(a, cJSON_CreateString(strings[i]));
    return a;
}

/* Add functions */
static cJSON_bool add_item_to_array(cJSON *array, cJSON *item) {
    cJSON *child = NULL;
    if (item == NULL || array == NULL || array == item) return false;
    child = array->child;
    if (child == NULL) {
        array->child = item;
        item->prev = item;
    } else {
        if (child->prev) {
            child->prev->next = item;
            item->prev = child->prev;
        }
        child->prev = item;
    }
    return true;
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemToArray(cJSON *array, cJSON *item) {
    return add_item_to_array(array, item);
}

static cJSON_bool add_item_to_object(cJSON *object, const char *string, cJSON *item, cJSON_bool const_string) {
    if (object == NULL || string == NULL || item == NULL || object == item) return false;
    if (const_string) {
        item->string = (char*)string;
        item->type |= cJSON_StringIsConst;
    } else {
        item->string = strdup(string);
        if (!item->string) return false;
    }
    return add_item_to_array(object, item);
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemToObject(cJSON *object, const char *string, cJSON *item) {
    return add_item_to_object(object, string, item, false);
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemToObjectCS(cJSON *object, const char *string, cJSON *item) {
    return add_item_to_object(object, string, item, true);
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemReferenceToArray(cJSON *array, cJSON *item) {
    if (array == NULL) return false;
    return add_item_to_array(array, cJSON_CreateObjectReference(item));
}

CJSON_PUBLIC(cJSON_bool) cJSON_AddItemReferenceToObject(cJSON *object, const char *string, cJSON *item) {
    if (object == NULL || string == NULL) return false;
    return add_item_to_object(object, string, cJSON_CreateObjectReference(item), false);
}

/* Detach/Delete functions */
CJSON_PUBLIC(cJSON *) cJSON_DetachItemViaPointer(cJSON *parent, cJSON * const item) {
    if (parent == NULL || item == NULL) return NULL;
    if (item != parent->child) {
        item->prev->next = item->next;
    }
    if (item->next) {
        item->next->prev = item->prev;
    }
    if (item == parent->child) {
        parent->child = item->next;
    } else if (item->next == NULL) {
        parent->child->prev = item->prev;
    }
    item->prev = NULL;
    item->next = NULL;
    return item;
}

CJSON_PUBLIC(cJSON *) cJSON_DetachItemFromArray(cJSON *array, int which) {
    if (which < 0) return NULL;
    return cJSON_DetachItemViaPointer(array, cJSON_GetArrayItem(array, which));
}

CJSON_PUBLIC(void) cJSON_DeleteItemFromArray(cJSON *array, int which) {
    cJSON_Delete(cJSON_DetachItemFromArray(array, which));
}

CJSON_PUBLIC(cJSON *) cJSON_DetachItemFromObject(cJSON *object, const char *string) {
    return cJSON_DetachItemViaPointer(object, cJSON_GetObjectItem(object, string));
}

CJSON_PUBLIC(cJSON *) cJSON_DetachItemFromObjectCaseSensitive(cJSON *object, const char *string) {
    return cJSON_DetachItemViaPointer(object, cJSON_GetObjectItemCaseSensitive(object, string));
}

CJSON_PUBLIC(void) cJSON_DeleteItemFromObject(cJSON *object, const char *string) {
    cJSON_Delete(cJSON_DetachItemFromObject(object, string));
}

CJSON_PUBLIC(void) cJSON_DeleteItemFromObjectCaseSensitive(cJSON *object, const char *string) {
    cJSON_Delete(cJSON_DetachItemFromObjectCaseSensitive(object, string));
}

/* Replace functions */
CJSON_PUBLIC(cJSON_bool) cJSON_InsertItemInArray(cJSON *array, int which, cJSON *newitem) {
    cJSON *after_inserted = cJSON_GetArrayItem(array, which);
    if (after_inserted == NULL) return add_item_to_array(array, newitem);
    newitem->next = after_inserted;
    newitem->prev = after_inserted->prev;
    after_inserted->prev = newitem;
    if (after_inserted == array->child) {
        array->child = newitem;
    } else {
        newitem->prev->next = newitem;
    }
    return true;
}

CJSON_PUBLIC(cJSON_bool) cJSON_ReplaceItemViaPointer(cJSON * const parent, cJSON * const item, cJSON * replacement) {
    if (parent == NULL || item == NULL || replacement == NULL || item == replacement) return false;
    if (replacement == item) return true;
    replacement->next = item->next;
    replacement->prev = item->prev;
    if (replacement->next) replacement->next->prev = replacement;
    if (parent->child == item) {
        if (parent->child->prev == parent->child) replacement->prev = replacement;
        parent->child = replacement;
    } else {
        if (replacement->prev) replacement->prev->next = replacement;
        if (replacement->next == NULL) parent->child->prev = replacement;
    }
    item->next = NULL;
    item->prev = NULL;
    cJSON_Delete(item);
    return true;
}

CJSON_PUBLIC(cJSON_bool) cJSON_ReplaceItemInArray(cJSON *array, int which, cJSON *newitem) {
    if (which < 0) return false;
    return cJSON_ReplaceItemViaPointer(array, cJSON_GetArrayItem(array, which), newitem);
}

CJSON_PUBLIC(cJSON_bool) cJSON_ReplaceItemInObject(cJSON *object, const char *string, cJSON *newitem) {
    if (newitem && newitem->string) { cJSON_free_fn(newitem->string); newitem->string = NULL; }
    if (newitem) newitem->string = strdup(string);
    return cJSON_ReplaceItemViaPointer(object, cJSON_GetObjectItem(object, string), newitem);
}

CJSON_PUBLIC(cJSON_bool) cJSON_ReplaceItemInObjectCaseSensitive(cJSON *object, const char *string, cJSON *newitem) {
    if (newitem && newitem->string) { cJSON_free_fn(newitem->string); newitem->string = NULL; }
    if (newitem) newitem->string = strdup(string);
    return cJSON_ReplaceItemViaPointer(object, cJSON_GetObjectItemCaseSensitive(object, string), newitem);
}

/* Duplicate */
CJSON_PUBLIC(cJSON *) cJSON_Duplicate(const cJSON *item, cJSON_bool recurse) {
    cJSON *newitem = NULL, *child = NULL, *next = NULL, *newchild = NULL;
    if (!item) return NULL;
    newitem = cJSON_New_Item();
    if (!newitem) return NULL;
    newitem->type = item->type & (~cJSON_IsReference);
    newitem->valueint = item->valueint;
    newitem->valuedouble = item->valuedouble;
    if (item->valuestring) {
        newitem->valuestring = strdup(item->valuestring);
        if (!newitem->valuestring) { cJSON_Delete(newitem); return NULL; }
    }
    if (item->string) {
        newitem->string = strdup(item->string);
        if (!newitem->string) { cJSON_Delete(newitem); return NULL; }
    }
    if (!recurse) return newitem;
    child = item->child;
    while (child) {
        newchild = cJSON_Duplicate(child, true);
        if (!newchild) { cJSON_Delete(newitem); return NULL; }
        if (next) { next->next = newchild; newchild->prev = next; next = newchild; }
        else { newitem->child = newchild; next = newchild; }
        child = child->next;
    }
    if (newitem->child) newitem->child->prev = newchild;
    return newitem;
}

CJSON_PUBLIC(cJSON_bool) cJSON_Compare(const cJSON * const a, const cJSON * const b, const cJSON_bool case_sensitive) {
    if (a == NULL || b == NULL || (a->type & 0xFF) != (b->type & 0xFF)) return false;
    switch (a->type & 0xFF) {
        case cJSON_False: case cJSON_True: case cJSON_NULL: return true;
        case cJSON_Number: return (a->valuedouble == b->valuedouble);
        case cJSON_String: case cJSON_Raw:
            if (a->valuestring == NULL || b->valuestring == NULL) return a->valuestring == b->valuestring;
            return strcmp(a->valuestring, b->valuestring) == 0;
        case cJSON_Array: {
            cJSON *a_el = a->child, *b_el = b->child;
            while (a_el && b_el) {
                if (!cJSON_Compare(a_el, b_el, case_sensitive)) return false;
                a_el = a_el->next; b_el = b_el->next;
            }
            return a_el == b_el;
        }
        case cJSON_Object: {
            cJSON *a_el = NULL;
            cJSON_ArrayForEach(a_el, a) {
                cJSON *b_el = case_sensitive ? cJSON_GetObjectItemCaseSensitive(b, a_el->string) : cJSON_GetObjectItem(b, a_el->string);
                if (!cJSON_Compare(a_el, b_el, case_sensitive)) return false;
            }
            return cJSON_GetArraySize(a) == cJSON_GetArraySize(b);
        }
        default: return false;
    }
}

CJSON_PUBLIC(void) cJSON_Minify(char *json) {
    char *into = json;
    if (json == NULL) return;
    while (*json) {
        if (*json == ' ' || *json == '\t' || *json == '\r' || *json == '\n') json++;
        else if (*json == '/' && json[1] == '/') while (*json && *json != '\n') json++;
        else if (*json == '/' && json[1] == '*') { while (*json && !(*json == '*' && json[1] == '/')) json++; json += 2; }
        else if (*json == '\"') { *into++ = *json++; while (*json && *json != '\"') { if (*json == '\\') *into++ = *json++; *into++ = *json++; } *into++ = *json++; }
        else *into++ = *json++;
    }
    *into = '\0';
}

/* Helper add functions */
CJSON_PUBLIC(cJSON*) cJSON_AddNullToObject(cJSON * const object, const char * const name) {
    cJSON *item = cJSON_CreateNull();
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddTrueToObject(cJSON * const object, const char * const name) {
    cJSON *item = cJSON_CreateTrue();
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddFalseToObject(cJSON * const object, const char * const name) {
    cJSON *item = cJSON_CreateFalse();
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddBoolToObject(cJSON * const object, const char * const name, const cJSON_bool boolean) {
    cJSON *item = cJSON_CreateBool(boolean);
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddNumberToObject(cJSON * const object, const char * const name, const double number) {
    cJSON *item = cJSON_CreateNumber(number);
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddStringToObject(cJSON * const object, const char * const name, const char * const string) {
    cJSON *item = cJSON_CreateString(string);
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddRawToObject(cJSON * const object, const char * const name, const char * const raw) {
    cJSON *item = cJSON_CreateRaw(raw);
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddObjectToObject(cJSON * const object, const char * const name) {
    cJSON *item = cJSON_CreateObject();
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(cJSON*) cJSON_AddArrayToObject(cJSON * const object, const char * const name) {
    cJSON *item = cJSON_CreateArray();
    if (cJSON_AddItemToObject(object, name, item)) return item;
    cJSON_Delete(item);
    return NULL;
}

CJSON_PUBLIC(double) cJSON_SetNumberHelper(cJSON *object, double number) {
    if (object == NULL) return (double)NAN;
    object->valueint = (number >= INT_MAX) ? INT_MAX : ((number <= INT_MIN) ? INT_MIN : (int)number);
    return object->valuedouble = number;
}

CJSON_PUBLIC(char*) cJSON_SetValuestring(cJSON *object, const char *valuestring) {
    char *copy = NULL;
    if (object == NULL || !(object->type & cJSON_String) || (object->type & cJSON_IsReference)) return NULL;
    if (strlen(valuestring) <= strlen(object->valuestring)) {
        strcpy(object->valuestring, valuestring);
        return object->valuestring;
    }
    copy = strdup(valuestring);
    if (copy == NULL) return NULL;
    if (object->valuestring) cJSON_free_fn(object->valuestring);
    object->valuestring = copy;
    return copy;
}
