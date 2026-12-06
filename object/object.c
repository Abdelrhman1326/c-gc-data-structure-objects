#include <limits.h> // INT_MAX
#include <stdint.h> // SIZE_MAX
#include <stdlib.h>
#include <string.h>

#include "object.h"

static object_t *object_alloc(object_type_t type) {
    object_t *obj = malloc(sizeof *obj);
    if (obj == NULL) {
        return NULL;
    }

    obj->type = type;
    return obj;
}

object_t *object_new_int(int value) {
    object_t *obj = object_alloc(OBJ_INTEGER);
    if (obj == NULL) {
        return NULL;
    }

    obj->data.v_int = value;
    return obj;
}

object_t *object_new_float(float value) {
    object_t *obj = object_alloc(OBJ_FLOAT);
    if (obj == NULL) {
        return NULL;
    }

    obj->data.v_float = value;
    return obj;
}

object_t *object_new_string(const char *value, size_t size) {
    object_t *obj = object_alloc(OBJ_STRING);
    if (obj == NULL) {
        return NULL;
    }

    char *copy = malloc(size + 1);
    if (copy == NULL) {
        free(obj);
        return NULL;
    }

    memcpy(copy, value, size);
    copy[size] = '\0';

    obj->data.v_string = copy;
    return obj;
}

object_t *object_new_object_array(array_type_t type, size_t capacity) {
    if (type != INTEGER_ARRAY && type != FLOAT_ARRAY && type != STRING_ARRAY)
        return NULL;

    object_t *obj = object_alloc(OBJ_ARRAY);
    if (obj == NULL) return NULL;

    object_array_t *array = malloc(sizeof *array);
    if (array == NULL) {
        free(obj);
        return NULL;
    }

    void *objects = NULL;

    if (capacity == 0) {
        capacity = 4;
    }

    size_t element_size;

    switch (array->type) {
        case INTEGER_ARRAY:
            element_size = sizeof(int);
            break;
        case FLOAT_ARRAY:
            element_size = sizeof(float);
            break;
        case STRING_ARRAY:
            element_size = sizeof(char *);
        default:
            return NULL;
    }

    objects = calloc(capacity, element_size);

    if (objects == NULL) {
        free(array);
        free(obj);
        return NULL;
    }

    array->type = type;
    array->objects = objects;
    array->size = 0;
    array->capacity = capacity;

    obj->data.v_object_array = array;

    return obj;
}

void array_add_at(const object_t *obj, size_t index, const void *value) {
    if (obj == NULL || value == NULL) return;
    if (obj->type != OBJ_ARRAY) return;

    object_array_t *array = obj->data.v_object_array;
    if (array == NULL || index > array->size) return;
    if (array->type == STRING_ARRAY && *(const char **)value == NULL) return;

    size_t element_size;

    switch (array->type) {
        case INTEGER_ARRAY:
            element_size = sizeof(int);
            break;
        case FLOAT_ARRAY:
            element_size = sizeof(float);
            break;
        case STRING_ARRAY:
            element_size = sizeof(char *);
            break;
        default:
            return;
    }

    // Grow if necessary
    if (array->size == array->capacity) {
        size_t old_capacity = array->capacity;
        size_t new_capacity = old_capacity == 0 ? 4 : old_capacity * 2;

        void *new_objects =
            realloc(array->objects, new_capacity * element_size);

        if (new_objects == NULL) return;

        array->objects = new_objects;
        array->capacity = new_capacity;

        // set all new slots to 0
        memset((char *)new_objects + old_capacity * element_size, 0,
               (new_capacity - old_capacity) * element_size);
    }

    switch (array->type) {
        case INTEGER_ARRAY: {
            int *items = array->objects;
            for (size_t i = array->size; i > index; i--)
                items[i] = items[i - 1];
            items[index] = *(const int *)value;
            break;
        }
        case FLOAT_ARRAY: {
            float *items = array->objects;
            for (size_t i = array->size; i > index; i--)
                items[i] = items[i - 1];
            items[index] = *(const float *)value;
            break;
        }
        case STRING_ARRAY: {
            char **items = array->objects;
            size_t len = strlen(*(const char **)value);
            // allocate heap space for the new char *
            char *copy = malloc((sizeof(char) * len) + 1);
            if (copy == NULL) return;
            memcpy(copy, *((const char **)value), (sizeof(char) * len) + 1); // (dst, src, size) // copy the passed (char *) to the allocated heap memory

            // each index of the array has a char *, and the array itself is a pointer
            // we have char **, we dont have to remove and reallocate spaces, just change the indices of the pointers
            for (size_t i = array->size; i > index; i--)
                items[i] = items[i - 1];
            ((char **)array->objects)[index] = copy; // make the index point to the new char *
            break;
        }
        default:
            return;
    }
    array->size++;
}

void array_set(const object_t *obj, size_t index, const void *value) {
    // set position index in obj to value
    if (obj == NULL || value == NULL) return;
    if (obj->type != OBJ_ARRAY) return;
    object_array_t *array = obj->data.v_object_array;
    if (array == NULL || array->objects == NULL || index >= array->size) return;

    switch (array->type) {
    case INTEGER_ARRAY:
        ((int *)array->objects)[index] = *(const int *)value;
        break;
    case FLOAT_ARRAY:
        ((float *)array->objects)[index] = *(const float *)value;
        break;
    case STRING_ARRAY: {
        char **target = &((char **)array->objects)[index];
        char *new_string = *(char **)value;
        size_t len = strlen(new_string);
        char *copy = malloc(len + 1);
        if (copy == NULL) return;
        memcpy(copy, new_string, len + 1);
        free(*target);
        *target = copy;
        break;
    }
    }
}

void array_append(const object_t *obj, const void *value) {
    if (obj == NULL || value == NULL || obj->type != OBJ_ARRAY) return;

    object_array_t *array = obj->data.v_object_array;
    if (array == NULL) return;
    if (array->type != INTEGER_ARRAY && array->type != FLOAT_ARRAY &&
        array->type != STRING_ARRAY)
        return;

    if (array->size < array->capacity) {
        switch (array->type) {
        case INTEGER_ARRAY:
            ((int *)array->objects)[array->size] = *(const int *)value;
            break;
        case FLOAT_ARRAY:
            ((float *)array->objects)[array->size] = *(const float *)value;
            break;
        case STRING_ARRAY: {
            char **target = &((char **)array->objects)[array->size];
            char *new_string = *((char **)value);
            if (new_string == NULL) return;

            size_t len = strlen(new_string);
            char *copy = malloc(len + 1);
            if (copy == NULL) return;
            memcpy(copy, new_string, len + 1);
            *target = copy;
            break;
        }
        default:
            return;
        }

        array->size++;
    } else {
        // expand the size before appending

        size_t element_size = array->type == INTEGER_ARRAY ? sizeof(int)
                              : array->type == FLOAT_ARRAY ? sizeof(float)
                                                           : sizeof(char *);

        if (array->capacity > SIZE_MAX / (element_size * 2)) return;

        void *new_objects =
            realloc(array->objects, array->capacity * 2 * element_size);

        if (new_objects == NULL) {
            return;
        }

        // the new allocated space starts at: base index + capacity * element
        // size start index, new value, number of bytes
        memset((char *)new_objects + array->capacity * element_size, 0,
               array->capacity * element_size);
        array->objects = new_objects;
        array->capacity = array->capacity * 2;

        switch (array->type) {
        case INTEGER_ARRAY:
            ((int *)array->objects)[array->size] = *(const int *)value;
            break;
        case FLOAT_ARRAY:
            ((float *)array->objects)[array->size] = *(const float *)value;
            break;
        case STRING_ARRAY: {
            char **target = &((char **)array->objects)[array->size];
            char *new_string = *((char **)value);
            if (new_string == NULL) return;

            size_t len = strlen(new_string);
            char *copy = malloc(len + 1);
            if (copy == NULL) return;
            memcpy(copy, new_string, len + 1);
            *target = copy;
            break;
        }
        default:
            return;
        }

        array->size++;
    }
}

void array_get(const object_t *obj, size_t index, void *out) {
    if (obj == NULL || out == NULL || obj->type != OBJ_ARRAY) return;

    object_array_t *array = obj->data.v_object_array;
    if (array == NULL || index >= array->size) return;

    switch (array->type) {
    case INTEGER_ARRAY:
        // void* out holds the address of the user's pointer (an int **)
        // cast it to int **, dereference once to reach the user's pointer,
        // and store the element's address in it
        *(int **)out = &((int *)array->objects)[index];
        break;
    case FLOAT_ARRAY:
        *(float **)out = &((float *)array->objects)[index];
        break;
    case STRING_ARRAY:
        // objects is a char ** (array of char *)
        // out holds the address of the user's pointer (a char ***),
        // so store the address of element `index` (a char **) in it
        *(char ***)out = &((char **)array->objects)[index];
        break;
    }
}

void array_pop(const object_t *obj, void *out) {
    if (obj == NULL || obj->type != OBJ_ARRAY) return;

    object_array_t *array = obj->data.v_object_array;
    if (array == NULL || array->size == 0) return;

    size_t last = array->size - 1;

    switch (array->type) {
    case INTEGER_ARRAY:
        if (out != NULL) *(int *)out = ((int *)array->objects)[last];
        ((int *)array->objects)[last] = 0;
        break;
    case FLOAT_ARRAY:
        if (out != NULL) *(float *)out = ((float *)array->objects)[last];
        ((float *)array->objects)[last] = 0.0f;
        break;
    default:
        return;
    }

    array->size--;
}

void array_remove_at(const object_t *obj, size_t index) {
    if (obj == NULL || obj->type != OBJ_ARRAY) return;

    object_array_t *array = obj->data.v_object_array;
    if (array == NULL || array->objects == NULL || index >= array->size) return;

    switch (array->type) {
    case INTEGER_ARRAY:
        for (size_t i = index + 1; i < array->size; i++)
            ((int *)array->objects)[i - 1] = ((int *)array->objects)[i];
        break;

    case FLOAT_ARRAY:
        for (size_t i = index + 1; i < array->size; i++)
            ((float *)array->objects)[i - 1] = ((float *)array->objects)[i];
        break;

    default:
        return;
    }

    array->size--;
}

int array_size(const object_t *obj) {
    if (obj == NULL || obj->type != OBJ_ARRAY) return -1;

    object_array_t *array = obj->data.v_object_array;
    if (array == NULL) return -1;
    if (array->size > INT_MAX) return -1;

    return (int)array->size;
}
