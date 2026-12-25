#include "value.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

static int reaches_array(Value value, const Array *target);
static int reaches_object(Value value, const Object *target);
static int array_reaches(const Array *from, const Array *target) {
    if (from == target) return 1;
    for (size_t i = 0; i < from->count; ++i)
        if (reaches_array(from->items[i], target)) return 1;
    return 0;
}
static int object_reaches(const Object *from, const Object *target) {
    if (from == target) return 1;
    for (size_t i = 0; i < from->count; ++i)
        if (reaches_object(from->entries[i].value, target)) return 1;
    return 0;
}
static int reaches_array(Value v, const Array *target) {
    if (v.type == VALUE_ARRAY && v.array) return array_reaches(v.array, target);
    if (v.type == VALUE_OBJECT && v.object) {
        for (size_t i=0;i<v.object->count;i++) if (reaches_array(v.object->entries[i].value,target)) return 1;
    }
    return 0;
}
static int reaches_object(Value v, const Object *target) {
    if (v.type == VALUE_OBJECT && v.object) return object_reaches(v.object,target);
    if (v.type == VALUE_ARRAY && v.array) {
        for (size_t i=0;i<v.array->count;i++) if (reaches_object(v.array->items[i],target)) return 1;
    }
    return 0;
}

Array *array_create(void) {
    Array *array = calloc(1, sizeof *array);
    if (array) array->references = 1;
    return array;
}

Value value_copy(Value value) {
    if (value.type == VALUE_STRING && value.string) {
        size_t n = strlen(value.string) + 1;
        char *copy = malloc(n);
        if (copy) memcpy(copy, value.string, n);
        value.string = copy;
    } else if (value.type == VALUE_ARRAY && value.array) {
        ++value.array->references;
    } else if (value.type == VALUE_OBJECT && value.object) {
        ++value.object->references;
    }
    return value;
}

void value_free(Value value) {
    if (value.type == VALUE_STRING) {
        free(value.string);
    } else if (value.type == VALUE_ARRAY && value.array && --value.array->references == 0) {
        for (size_t i = 0; i < value.array->count; ++i) value_free(value.array->items[i]);
        free(value.array->items);
        free(value.array);
    } else if (value.type == VALUE_OBJECT && value.object && --value.object->references == 0) {
        for (size_t i=0;i<value.object->count;i++) {
            free(value.object->entries[i].key);
            value_free(value.object->entries[i].value);
        }
        free(value.object->entries);
        free(value.object);
    }
}

static int array_reserve(Array *array, size_t needed) {
    if (needed <= array->capacity) return 1;
    if (needed > (size_t)-1 / sizeof *array->items) return 0;
    size_t capacity = array->capacity ? array->capacity : 4;
    while (capacity < needed) {
        if (capacity > (size_t)-1 / 2) return 0;
        capacity *= 2;
    }
    if (capacity > (size_t)-1 / sizeof *array->items) return 0;
    Value *items = realloc(array->items, capacity * sizeof *items);
    if (!items) return 0;
    array->items = items;
    array->capacity = capacity;
    return 1;
}

int array_push(Array *array, Value value) {
    if (!array || array->count == (size_t)-1 || reaches_array(value, array)) return 0;
    if (!array_reserve(array, array->count + 1)) return 0;
    Value owned = value_copy(value);
    if ((owned.type == VALUE_STRING && value.string && !owned.string) || (owned.type == VALUE_ARRAY && value.array && !owned.array) || (owned.type == VALUE_OBJECT && value.object && !owned.object)) return 0;
    array->items[array->count++] = owned;
    return 1;
}

int array_set(Array *array, size_t index, Value value) {
    if (!array || index >= array->count || reaches_array(value, array)) return 0;
    Value owned = value_copy(value);
    if ((owned.type == VALUE_STRING && value.string && !owned.string) || (owned.type == VALUE_ARRAY && value.array && !owned.array) || (owned.type == VALUE_OBJECT && value.object && !owned.object)) return 0;
    value_free(array->items[index]);
    array->items[index] = owned;
    return 1;
}

int array_get(const Array *array, size_t index, Value *out) {
    if (!array || !out || index >= array->count) return 0;
    *out = value_copy(array->items[index]);
    return !(out->type == VALUE_STRING && array->items[index].string && !out->string);
}

int array_pop(Array *array, Value *out) {
    if (!array || !out || !array->count) return 0;
    *out = array->items[--array->count];
    return 1;
}

char *value_string(Value value) {
    char buffer[64];
    if (value.type == VALUE_STRING) return dup(value.string ? value.string : "");
    if (value.type == VALUE_FUNCTION) return dup("<function>");
    if (value.type == VALUE_ARRAY) return dup("<array>");
    if (value.type == VALUE_OBJECT) return dup("<object>");
    if (value.type == VALUE_NULL) return dup("null");
    if (value.type == VALUE_BOOL) return dup(value.number ? "true" : "false");
    snprintf(buffer, sizeof buffer, "%.15g", value.number);
    return dup(buffer);
}

int value_truthy(Value value) {
    return value.type == VALUE_BOOL ? value.number != 0 :
           value.type == VALUE_NUMBER ? value.number != 0 :
           value.type == VALUE_STRING ? value.string && *value.string :
           value.type == VALUE_ARRAY || value.type == VALUE_OBJECT || value.type == VALUE_FUNCTION;
}

Object *object_create(void) {
    Object *object=calloc(1,sizeof *object);
    if(object)object->references=1;
    return object;
}

int object_get(const Object *object,const char *key,Value *out) {
    if(!object||!key||!out)return 0;
    for(size_t i=0;i<object->count;i++)if(strcmp(object->entries[i].key,key)==0){
        *out=value_copy(object->entries[i].value);
        return !(out->type==VALUE_STRING&&object->entries[i].value.string&&!out->string);
    }
    return 0;
}

int object_set(Object *object,const char *key,Value value) {
    if(!object||!key)return 0;
    if(value.type==VALUE_OBJECT&&value.object&&reaches_object(value,object))return 0;
    if(value.type==VALUE_ARRAY&&value.array&&reaches_object(value,object))return 0;
    size_t index=object->count;
    for(size_t i=0;i<object->count;i++)if(strcmp(object->entries[i].key,key)==0){index=i;break;}
    Value owned=value_copy(value);
    if(owned.type==VALUE_STRING&&value.string&&!owned.string)return 0;
    if(index<object->count){value_free(object->entries[index].value);object->entries[index].value=owned;return 1;}
    size_t len=strlen(key)+1;char *keycopy=malloc(len);
    if(!keycopy){value_free(owned);return 0;}memcpy(keycopy,key,len);
    if(object->count==object->capacity){size_t cap=object->capacity?object->capacity*2:4;if(cap<object->capacity||cap>(size_t)-1/sizeof(ObjectEntry)){free(keycopy);value_free(owned);return 0;}ObjectEntry*entries=realloc(object->entries,cap*sizeof*entries);if(!entries){free(keycopy);value_free(owned);return 0;}object->entries=entries;object->capacity=cap;}
    object->entries[object->count++]=(ObjectEntry){keycopy,owned};return 1;
}
