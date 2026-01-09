/**
 * @file eJSON.h
 * @brief Lightweight zero-copy JSON library
 *
 * Keys and string values point directly into the original JSON buffer.
 * Supports objects, arrays, strings, numbers, booleans, and null.
 *
 * @author Gerard Zagema
 * @version 1.0.0
 */

#ifndef EJSON_H
#define EJSON_H

#include <stddef.h>
#include <stdbool.h>

/**
 * @brief JSON node types
 */
enum eJSON_Type {
    eJSON_Object = 1,
    eJSON_Array,
    eJSON_String,
    eJSON_Number,
    eJSON_Bool,
    eJSON_Null
};

/**
 * @brief eJSON node structure
 */
typedef struct eJSON {
    struct eJSON *next;    ///< Next sibling
    struct eJSON *prev;    ///< Previous sibling
    struct eJSON *child;   ///< First child (for objects/arrays)

    int type;              ///< Type of this node
    char *key;             ///< Key string (points into original JSON buffer)
    bool dupString;        ///< Flag if the string is a copy which must be released

    union {                ///< Value of the node
        char *str;         ///< For strings (points into original buffer)
        double num;        ///< For numbers
        bool boolean;      ///< For booleans
    } value;
} eJSON;


/**
 * @brief Parse a JSON buffer
 * @param buf Pointer to JSON buffer (mutable)
 * @param len Length of buffer
 * @return eJSON* Root node (must call eJSON_Delete)
 */
eJSON* eJSON_ParseBuffer(char *buf, size_t len);

/**
 * @brief Free an eJSON tree
 * @param item Root node
 */
void eJSON_Delete(eJSON *item);

/**
 * @brief Create a string node and attach to parent
 * @param key Key string
 * @param str Value string (points directly into JSON buffer)
 * @param parent Parent node (optional)
 * @return eJSON* Newly created node
 */
eJSON* eJSON_CreateString(char *key, const char *str, eJSON *parent);

/**
 * @brief Create a string node and attach to parent, the string is copied
 *        Use this for mutable strings ( non const char*), but be aware of heap usage
 * @param key Key string
 * @param str Value string (points directly into JSON buffer)
 * @param parent Parent node (optional)
 * @return eJSON* Newly created node
 */
eJSON* eJSON_CreateDupString(char *key, const char *str, eJSON *parent);

/**
 * @brief Create a numeric node and attach to parent
 * @param key Key string
 * @param num Value
 * @param parent Parent node (optional)
 * @return eJSON* Newly created node
 */
eJSON* eJSON_CreateNumber(char *key, double num, eJSON *parent);

/**
 * @brief Create a boolean node and attach to parent
 * @param key Key string
 * @param b Value
 * @param parent Parent node (optional)
 * @return eJSON* Newly created node
 */
eJSON* eJSON_CreateBool(char *key, bool b, eJSON *parent);

/**
 * @brief Create an array node and attach to parent
 * @param key Key string
 * @param parent Parent node (optional)
 * @return eJSON* Newly created node
 */
eJSON* eJSON_AddArray(char *key, eJSON *parent);

/**
 * @brief Create an object node and attach to parent
 * @param key Key string
 * @param parent Parent node (optional)
 * @return eJSON* Newly created node
 */
eJSON* eJSON_AddObject(char *key, eJSON *parent);

/**
 * @brief Get a child object by key
 * @param obj Parent object
 * @param key Key string
 * @return eJSON* Child node or NULL if not found
 */
eJSON* eJSON_GetObjectItem(eJSON *obj, const char *key);

/**
 * @brief Convert eJSON tree to malloc'ed string
 * @param root Root node
 * @return char* JSON string (must free)
 */
char* eJSON_StreamToString(eJSON *root);

#endif // EJSON_H
