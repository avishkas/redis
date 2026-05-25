#include <stdlib.h>

static const int INIT_SIZE = 100;

typedef struct {
    int size;
    int curLen;
    int typeSize;
    void *data;
} Vector;

Vector* initVector(int typeSize) {
    Vector *vec = (Vector*)malloc(sizeof(Vector));
    vec->size = INIT_SIZE;
    vec->typeSize = typeSize;
    vec->curLen = 0;
    vec->data = malloc(INIT_SIZE*typeSize);
    return vec;
}

int appendVec(Vector *vec, void* elem) {
    if (vec->curLen == vec->size) {
        // reallocat mem
    }

    void *pos = vec->data + (vec->typeSize * vec->curLen);
    // *pos = *vec;

    // vec.
    return -1;
}