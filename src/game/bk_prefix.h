#ifndef AM3D_BK_PREFIX_H
#define AM3D_BK_PREFIX_H

#include <stdbool.h>
#include <stdint.h>

/* Read a bk prefix from a buffer with at least five readable bytes.
   A match writes the selector word. */
bool parse_bk_prefix(const int8_t *name, uint32_t *selector);

#endif
