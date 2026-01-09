# eJSON

**eJSON** is a lightweight, zero-copy JSON parser and serializer written in C.
It is designed for embedded systems, low-memory environments, and applications
where performance and minimal allocations matter.

The library provides:

- A small in-memory JSON tree
- Zero-copy parsing (strings reference the original mutable buffer)
- Manual JSON construction (objects, arrays, values)
- JSON serialization back to text

No external dependencies are required beyond the C standard library.

---

## Design Goals

### Zero-copy parsing
Parsed strings directly reference the input buffer.  
No automatic string duplication unless explicitly requested.

### Low memory footprint
Simple linked-node representation with minimal heap allocations.

### Embedded-friendly
Predictable memory usage, no platform dependencies, suitable for firmware.

### Explicit ownership
The caller controls buffer lifetime. Duplicated strings are clearly marked and freed.

---

## Limitations

This implementation is intentionally minimal:

- UTF-8 escape sequences are not decoded
- Numbers are parsed as `double` but serialized as 32-bit integers
- No pretty-printing or formatting options
- Input buffer is modified during parsing

This makes eJSON suitable for controlled JSON inputs, configuration blobs, and IPC payloads.

---

## Basic Usage

### Parsing JSON (Zero-Copy)

```c
char json[] = "{ \"id\": 42, \"name\": \"sensor\", \"enabled\": true }";
eJSON *root = eJSON_ParseBuffer(json, strlen(json));
```
⚠️ The input buffer is modified in-place.  
⚠️ The buffer must remain valid for the lifetime of the parsed tree.

---
### Accessing Object Members
```c
eJSON *id = eJSON_GetObjectItem(root, "id");
eJSON *name = eJSON_GetObjectItem(root, "name");
eJSON *enabled = eJSON_GetObjectItem(root, "enabled");

if (id && id->type == eJSON_Number) {
    printf("ID = %d\n", (int)id->value.num);
}
```
---

### Parsing Arrays

```c
char json[] = "[1, 2, 3, 4]";

eJSON *array = eJSON_ParseBuffer(json, strlen(json));

for (eJSON *item = array->child; item; item = item->next) {
    printf("Value: %d\n", (int)item->value.num);
}
```
## Building JSON Programmatically

### Creating a JSON Object

```c
eJSON *root = eJSON_AddObject(NULL, NULL);

eJSON_CreateNumber("id", 1001, root);
eJSON_CreateString("name", "device", root);
eJSON_CreateBool("active", true, root);
```
---
### Creating and Wrapping Arrays

```c
eJSON *root = eJSON_AddObject(NULL, NULL);
eJSON *arr = eJSON_AddArray("values", root);

eJSON_CreateNumber(NULL, 10, arr);
eJSON_CreateNumber(NULL, 20, arr);
eJSON_CreateNumber(NULL, 30, arr);
```

Resulting JSON:

```c
{
  "values": [10, 20, 30]
}
```
---

### Serializing JSON

```c
char *out = eJSON_StreamToString(root);

printf("%s\n", out);

free(out);
```
⚠️ The returned string is heap-allocated and must be freed by the caller.

---
## Memory Management

### Deleting a Tree

```c
eJSON_Delete(root);
```


- Recursively frees all nodes
- Frees duplicated strings only (`eJSON_CreateDupString`)
- Does **not** free the original parse buffer

---

## String Ownership Rules

| Function                  | String Ownership     |
|----------------------------|-------------------|
| `eJSON_CreateString`       | Caller owns        |
| `eJSON_CreateDupString`    | eJSON owns         |
| Parsing (`eJSON_ParseBuffer`) | Input buffer     |

---

## Typical Use Cases

- Lwip ( or other) Ajax response parser
- JSON-based IPC
- Protocol adapters
- Lightweight logging / telemetry payloads
- Controlled JSON parsing where input is trusted


