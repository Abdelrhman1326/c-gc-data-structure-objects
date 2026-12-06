#ifndef OBJECT_H
#define OBJECT_H

#include <stddef.h>

typedef enum ObjectType {
    OBJ_INTEGER,
    OBJ_FLOAT,
    OBJ_STRING,
    OBJ_ARRAY,
} object_type_t;

typedef enum ArrayType {
    INTEGER_ARRAY,
    FLOAT_ARRAY,
    STRING_ARRAY,
} array_type_t;

typedef struct ObjectArray object_array_t;

typedef union ObjectData {
    int v_int;
    float v_float;
    char *v_string;
    object_array_t *v_object_array;
} object_data_t;

typedef struct Object {
    object_type_t type;
    object_data_t data;
} object_t;

struct ObjectArray {
    array_type_t type;
    void *objects;
    size_t size;
    size_t capacity;
};

object_t *object_new_int(int value);
object_t *object_new_float(float value);
object_t *object_new_string(const char *value, size_t size);
object_t *object_new_object_array(array_type_t type, size_t capacity);

void array_set(const object_t *obj, size_t index, const void *value); //TODO: SUPPORT STRINGS (OBJ_STRING)
void array_append(const object_t *obj, const void *value); //TODO: SUPPORT STRINGS (OBJ_STRING)
void array_add_at(const object_t *obj, size_t index, const void *value); //TODO: SUPPORT STRINGS (OBJ_STRING)
void array_get(const object_t *obj, size_t index, void *out); //TODO: SUPPORT STRINGS (OBJ_STRING)
void array_remove_at(const object_t *obj, size_t index); //TODO: SUPPORT STRINGS (OBJ_STRING)
void array_pop(const object_t *obj, void *out); //TODO: SUPPORT STRINGS (OBJ_STRING)
int array_size(const object_t *obj); //TODO: SUPPORT STRINGS (OBJ_STRING)

#endif