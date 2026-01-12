/**
 * @file eJSON.c
 * @brief Implementation of zero-copy eJSON library
 *
 * This file implements creation, manipulation, serialization, and parsing
 * of a lightweight JSON tree structure. Parsing and string handling are
 * designed to be zero-copy where possible.
 *
 * @section License
 *
 * Be happy
 *
 * @author Gerard Zagema
 * @version 1.0.0
 */

#include "eJSON.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/////////////////////////////////////////////////
// Internal helper functions
/////////////////////////////////////////////////

/**
 * @brief Attach a child node to a parent node.
 *
 * Adds the child to the end of the parent's linked child list.
 * Updates next/prev pointers accordingly.
 *
 * @param parent Parent eJSON node
 * @param child  Child eJSON node to attach
 */
static void eJSON_AddChild(eJSON *parent, eJSON *child)
{
    if (!parent || !child) {
        return;
    }

    if (!parent->child) {
        parent->child = child;
    }
    else {
        eJSON *last = parent->child;
        while (last->next) {
            last = last->next;
        }
        last->next = child;
        child->prev = last;
    }
}

/**
 * @brief Advance a buffer pointer past whitespace.
 *
 * Consumes ASCII whitespace characters and updates both the pointer
 * and remaining length.
 *
 * @param p         Pointer to current buffer position
 * @param remaining Remaining number of bytes in the buffer
 */
static void skip_whitespace(char **p, size_t *remaining)
{
    while (*remaining && isspace((unsigned char)**p)) {
        (*p)++;
        (*remaining)--;
    }
}

/////////////////////////////////////////////////
// Node creators
/////////////////////////////////////////////////

/**
 * @brief Create a JSON string node (zero-copy).
 *
 * The string pointer is stored directly without duplication.
 * The caller must ensure the string remains valid for the node's lifetime.
 *
 * @param key    Optional object key (may be NULL)
 * @param str    String value (not copied)
 * @param parent Optional parent node
 *
 * @return Newly allocated eJSON node or NULL on allocation failure
 */
eJSON* eJSON_CreateString(char *key, const char *str, eJSON *parent)
{
    eJSON *node = (eJSON*)malloc(sizeof(eJSON));
    if(!node) {
        return NULL;
    }
    node->type = eJSON_String;
    node->dupString=false;
    node->key = key;
    node->value.str = (char*)str;
    node->next = node->prev = node->child = NULL;
    if(parent) {
        eJSON_AddChild(parent, node);
    }
    return node;
}

/**
 * @brief Create a JSON string node with duplicated storage.
 *
 * Allocates and owns a copy of the input string.
 * The duplicated string is freed during eJSON_Delete().
 *
 * @param key    Optional object key
 * @param str    String value to duplicate
 * @param parent Optional parent node
 *
 * @return Newly allocated eJSON node or NULL on failure
 */
eJSON* eJSON_CreateDupString(char *key, const char *str, eJSON *parent)
{
    eJSON *node = NULL;
    char *ds = strdup(str);
    if(ds) {
        node = eJSON_CreateString(key, ds, parent);
        if(node) {
            node->dupString = true;
        }
        else {
            free(ds);
        }
    }
    return node;
}

/**
 * @brief Create a JSON number node.
 *
 * @param key    Optional object key
 * @param num    Numeric value
 * @param parent Optional parent node
 *
 * @return Newly allocated eJSON node or NULL on failure
 */
eJSON* eJSON_CreateNumber(char *key, double num, eJSON *parent)
{
    eJSON *node = (eJSON*)malloc(sizeof(eJSON));
    if(!node) {
        return NULL;
    }
    node->type = eJSON_Number;
    node->key = key;
    node->value.num = num;
    node->next = node->prev = node->child = NULL;
    if(parent) {
        eJSON_AddChild(parent, node);
    }
    return node;
}

/**
 * @brief Create a JSON boolean node.
 *
 * @param key    Optional object key
 * @param b      Boolean value
 * @param parent Optional parent node
 *
 * @return Newly allocated eJSON node or NULL on failure
 */
eJSON* eJSON_CreateBool(char *key, bool b, eJSON *parent)
{
    eJSON *node = (eJSON*)malloc(sizeof(eJSON));
    if(!node) {
        return NULL;
    }
    node->type = eJSON_Bool;
    node->key = key;
    node->value.boolean = b;
    node->next = node->prev = node->child = NULL;
    if(parent) {
        eJSON_AddChild(parent, node);
    }
    return node;
}

/**
 * @brief Create a JSON array node.
 *
 * @param key    Optional object key
 * @param parent Optional parent node
 *
 * @return Newly allocated eJSON array node or NULL on failure
 */
eJSON* eJSON_AddArray(char *key, eJSON *parent)
{
    eJSON *node = (eJSON*)malloc(sizeof(eJSON));
    if(!node) {
        return NULL;
    }
    node->type = eJSON_Array;
    node->key = key;
    node->next = node->prev = node->child = NULL;
    if(parent) {
        eJSON_AddChild(parent, node);
    }
    return node;
}

/**
 * @brief Create a JSON object node.
 *
 * @param key    Optional object key
 * @param parent Optional parent node
 *
 * @return Newly allocated eJSON object node or NULL on failure
 */
eJSON* eJSON_AddObject(char *key, eJSON *parent)
{
    eJSON *node = (eJSON*)malloc(sizeof(eJSON));
    if(!node) {
        return NULL;
    }
    node->type = eJSON_Object;
    node->key = key;
    node->next = node->prev = node->child = NULL;
    if(parent) {
        eJSON_AddChild(parent, node);
    }
    return node;
}

/////////////////////////////////////////////////
// Tree delete
/////////////////////////////////////////////////

/**
 * @brief Recursively delete an eJSON tree.
 *
 * Frees the node, its children, siblings, and any owned string data.
 *
 * @param item Root of the subtree to delete
 */
void eJSON_Delete(eJSON *item)
{
    if(!item) {
        return;
    }
    if( (item->type == eJSON_String) && item->dupString) {
        free(item->value.str);
    }
    if(item->child) {
        eJSON_Delete(item->child);
    }
    if(item->next) {
        eJSON_Delete(item->next);
    }
    free(item);
}

/////////////////////////////////////////////////
// Object access
/////////////////////////////////////////////////

/**
 * @brief Retrieve a value from a JSON object by key.
 *
 * Searches only the immediate children of the object.
 *
 * @param obj JSON object node
 * @param key Key name to search for
 *
 * @return Matching child node or NULL if not found
 */
eJSON* eJSON_GetObjectItem(eJSON *obj, const char *key)
{
    if(!obj || obj->type != eJSON_Object || !key) {
        return NULL;
    }
    eJSON *child = obj->child;
    while(child) {
        if(child->key && strcmp(child->key,key)==0) {
            return child;
        }
        child = child->next;
    }
    return NULL;
}

/////////////////////////////////////////////////
// Streaming
/////////////////////////////////////////////////

/**
 * @brief Internal dynamic buffer used during JSON serialization.
 */
typedef struct {
    char *buf;   /**< Output buffer */
    size_t len;  /**< Current length */
    size_t cap;  /**< Allocated capacity */
} eJSON_Buffer;

/**
 * @brief Ensure output buffer has enough capacity.
 *
 * Grows the buffer exponentially as needed.
 *
 * @param b   Buffer to resize
 * @param add Additional bytes required
 */
static void eJSON_EnsureCapacity(eJSON_Buffer *b, size_t add)
{
    if(b->len + add + 1 >= b->cap) {
        while(b->len + add + 1 >= b->cap) {
            b->cap *= 2;
        }
        b->buf = (char*)realloc(b->buf,b->cap);
    }
}

/**
 * @brief Append a string to the output buffer.
 *
 * @param b Output buffer
 * @param s Null-terminated string to append
 */
static void eJSON_Append(eJSON_Buffer *b, const char *s)
{
    size_t slen = strlen(s);
    eJSON_EnsureCapacity(b,slen);
    memcpy(b->buf + b->len,s,slen);
    b->len += slen;
    b->buf[b->len]='\0';
}

/**
 * @brief Append a single character to the output buffer.
 *
 * @param b Output buffer
 * @param c Character to append
 */
static void eJSON_AppendChar(eJSON_Buffer *b, char c)
{
    eJSON_EnsureCapacity(b,1);
    b->buf[b->len++] = c;
    b->buf[b->len] = '\0';
}

/**
 * @brief Append a JSON-escaped string.
 *
 * Escapes control characters and wraps the string in quotes.
 *
 * @param b Output buffer
 * @param s Raw string to escape
 */
static void eJSON_AppendEscaped(eJSON_Buffer *b, const char *s)
{
    eJSON_AppendChar(b, '"');
    while (*s) {
        switch (*s) {
            case '"':
                eJSON_Append(b, "\\\"");
                break;
            case '\\':
                eJSON_Append(b, "\\\\");
                break;
            case '\b':
                eJSON_Append(b, "\\b");
                break;
            case '\f':
                eJSON_Append(b, "\\f");
                break;
            case '\n':
                eJSON_Append(b, "\\n");
                break;
            case '\r':
                eJSON_Append(b, "\\r");
                break;
            case '\t':
                eJSON_Append(b, "\\t");
                break;
            default:
                if ((unsigned char)*s < 0x20) {
                    char tmp[7];
                    snprintf(tmp, sizeof(tmp), "\\u%04x", (unsigned char)*s);
                    eJSON_Append(b, tmp);
                }
                else {
                    eJSON_AppendChar(b, *s);
                }
        }
        s++;
    }
    eJSON_AppendChar(b, '"');
}

/**
 * @brief Recursively serialize an eJSON node.
 *
 * @param node Node to serialize
 * @param b    Output buffer
 */
static void eJSON_StreamInternal(eJSON *node, eJSON_Buffer *b)
{
    if (!node) {
        return;
    }

    switch(node->type) {
        case eJSON_String:
            eJSON_AppendEscaped(b, node->value.str);
            break;
        case eJSON_Number: {
                char tmp[16];
                uint32_t v = (uint32_t)node->value.num;
                snprintf(tmp, sizeof(tmp), "%lu", (unsigned long)v);
                eJSON_Append(b, tmp);
                break;
            }
        case eJSON_Bool:
            eJSON_Append(b, node->value.boolean ? "true" : "false");
            break;
        case eJSON_Null:
            eJSON_Append(b, "null");
            break;
        case eJSON_Object: {
                eJSON_AppendChar(b, '{');
                eJSON *child = node->child;
                while (child) {
                    if (child != node->child) {
                        eJSON_AppendChar(b, ',');
                    }
                    eJSON_AppendEscaped(b, child->key);
                    eJSON_AppendChar(b, ':');
                    eJSON_StreamInternal(child, b);
                    child = child->next;
                }
                eJSON_AppendChar(b, '}');
                break;
            }
        case eJSON_Array: {
                eJSON_AppendChar(b, '[');
                eJSON *child = node->child;
                while (child) {
                    if (child != node->child) {
                        eJSON_AppendChar(b, ',');
                    }
                    eJSON_StreamInternal(child, b);
                    child = child->next;
                }
                eJSON_AppendChar(b, ']');
                break;
            }
    }
}

/**
 * @brief Serialize an eJSON tree into a JSON string.
 *
 * The returned string is heap-allocated and must be freed by the caller.
 *
 * @param root Root node to serialize
 *
 * @return JSON string or NULL on failure
 */
char* eJSON_StreamToString(eJSON *root)
{
    if (!root) {
        return NULL;
    }

    eJSON_Buffer b;
    b.cap = 512;
    b.len = 0;
    b.buf = (char*)malloc(b.cap);
    if (!b.buf) {
        return NULL;
    }
    b.buf[0] = '\0';

    eJSON_StreamInternal(root, &b);
    return b.buf;
}

/////////////////////////////////////////////////
// Parsing (simplified, length-based, zero-copy)
/////////////////////////////////////////////////

/**
 * @brief Parse a JSON value from a buffer.
 *
 * @param p         Current parse position
 * @param remaining Remaining buffer length
 *
 * @return Parsed eJSON node or NULL
 */
static eJSON* parse_value(char **p, size_t *remaining);

/**
 * @brief Parse a JSON string in-place.
 *
 * Replaces the closing quote with a null terminator.
 *
 * @param p         Current parse position
 * @param remaining Remaining buffer length
 *
 * @return Pointer to string contents or NULL on error
 */
static char* parse_string(char **p, size_t *remaining)
{
    if (!*remaining || **p != '"') {
        return NULL;
    }

    (*p)++;
    (*remaining)--;
    char *start = *p;

    while (*remaining && **p != '"') {
        if (**p == '\0') {
            return NULL;    // cannot read beyond null
        }
        (*p)++;
        (*remaining)--;
    }

    if (!*remaining || **p != '"') {
        return NULL;    // unterminated string
    }
    **p = '\0';
    (*p)++;
    (*remaining)--;
    return start;
}

/**
 * @brief Parse a JSON number.
 *
 * @param p         Current parse position
 * @param remaining Remaining buffer length
 *
 * @return Parsed numeric value
 */
static double parse_number(char **p, size_t *remaining)
{
    char buf[64]= {0};
    size_t i=0;
    while(*remaining && (isdigit((unsigned char)**p) || **p=='-' || **p=='.' || **p=='e' || **p=='E' || **p=='+')) {
        if(i<sizeof(buf)-1) {
            buf[i++] = **p;
        }
        (*p)++;
        (*remaining)--;
    }
    return strtod(buf,NULL);
}

/**
 * @brief Parse a JSON object.
 *
 * @param p         Current parse position
 * @param remaining Remaining buffer length
 *
 * @return Parsed object node
 */
static eJSON* parse_object(char **p, size_t *remaining)
{
    if (!*remaining || **p != '{') {
        return NULL;
    }
    (*p)++;
    (*remaining)--;
    eJSON *obj = eJSON_AddObject(NULL, NULL);

    skip_whitespace(p, remaining);
    while (*remaining && **p != '}') {
        char *key = parse_string(p, remaining);
        if (!key) {
            eJSON_Delete(obj);
            return NULL;
        }

        skip_whitespace(p, remaining);
        if (!*remaining || **p != ':') {
            eJSON_Delete(obj);
            return NULL;
        }
        (*p)++;
        (*remaining)--;

        skip_whitespace(p, remaining);
        eJSON *val = parse_value(p, remaining);
        if (!val) {
            eJSON_Delete(obj);
            return NULL;
        }

        val->key = key;
        eJSON_AddChild(obj, val);

        skip_whitespace(p, remaining);
        if (*remaining && **p == ',') {
            (*p)++;
            (*remaining)--;
            skip_whitespace(p, remaining);
        }
    }

    if (!*remaining || **p != '}') {
        eJSON_Delete(obj);
        return NULL;
    }
    (*p)++;
    (*remaining)--;
    return obj;
}

/**
 * @brief Parse a JSON array.
 *
 * @param p         Current parse position
 * @param remaining Remaining buffer length
 *
 * @return Parsed array node
 */
static eJSON* parse_array(char **p, size_t *remaining)
{
    if (!*remaining || **p != '[') {
        return NULL;
    }
    (*p)++;
    (*remaining)--;
    eJSON *arr = eJSON_AddArray(NULL, NULL);

    skip_whitespace(p, remaining);
    while (*remaining && **p != ']') {
        eJSON *val = parse_value(p, remaining);
        if (!val) {
            eJSON_Delete(arr);
            return NULL;
        }

        eJSON_AddChild(arr, val);

        skip_whitespace(p, remaining);
        if (*remaining && **p == ',') {
            (*p)++;
            (*remaining)--;
            skip_whitespace(p, remaining);
        }
    }

    if (!*remaining || **p != ']') {
        eJSON_Delete(arr);
        return NULL;
    }
    (*p)++;
    (*remaining)--;
    return arr;
}

/**
 * @brief Parse any JSON value.
 *
 * @param p         Current parse position
 * @param remaining Remaining buffer length
 *
 * @return Parsed eJSON node
 */
static eJSON* parse_value(char **p, size_t *remaining)
{
    skip_whitespace(p, remaining);
    if (!*remaining || **p == '\0') {
        return NULL;
    }

    if (**p == '"') {
        char *str = parse_string(p, remaining);
        return str ? eJSON_CreateString(NULL, str, NULL) : NULL;
    }
    else if (**p == '{') {
        return parse_object(p, remaining);
    }
    else if (**p == '[') {
        return parse_array(p, remaining);
    }
    else if (*remaining >= 4 && memcmp(*p, "true", 4) == 0) {
        *p += 4;
        *remaining -= 4;
        return eJSON_CreateBool(NULL, true, NULL);
    }
    else if (*remaining >= 5 && memcmp(*p, "false", 5) == 0) {
        *p += 5;
        *remaining -= 5;
        return eJSON_CreateBool(NULL, false, NULL);
    }
    else if (*remaining >= 4 && memcmp(*p, "null", 4) == 0) {
        *p += 4;
        *remaining -= 4;
        eJSON *n = (eJSON*)malloc(sizeof(eJSON));
        if (!n) {
            return NULL;
        }
        n->type = eJSON_Null;
        n->key = NULL;
        n->child = n->next = n->prev = NULL;
        return n;
    }
    else {
        double num = parse_number(p, remaining);
        return eJSON_CreateNumber(NULL, num, NULL);
    }
}
/**
 * @brief Parse a JSON buffer into an eJSON tree.
 *
 * Parsing is length-based and modifies the buffer in-place.
 *
 * @param buf JSON input buffer
 * @param len Length of the buffer
 *
 * @return Root eJSON node or NULL on error
 */
eJSON* eJSON_ParseBuffer(char *buf, size_t len)
{
    if (!buf || len == 0) {
        return NULL;
    }

    // Find the first null terminator
    size_t actual_len = 0;
    while (actual_len < len && buf[actual_len] != '\0') {
        actual_len++;
    }

    // Buffer must end exactly at first '\0'
    if (actual_len != len) {
        return NULL;
    }

    char *p = buf;
    size_t remaining = len;

    eJSON *root = parse_value(&p, &remaining);
    if (!root) {
        return NULL;
    }

    // Ensure no extra non-whitespace characters remain
    skip_whitespace(&p, &remaining);
    if (remaining != 0) {
        eJSON_Delete(root);
        return NULL;
    }

    return root;
}
