#include "error.h"
#include <stdio.h>

void error_at(const char *file, int line, int column, const char *message) {
    fprintf(stderr, "%s:%d:%d: error: %s\n", file, line, column, message);
}
