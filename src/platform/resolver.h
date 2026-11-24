#ifndef AM3D_RESOLVER_H
#define AM3D_RESOLVER_H

#include <stddef.h>
#include <stdint.h>

/* Read one loose file. mods_dir is tried first, then disc_dir.
   On success the bytes are malloc'd into *out and *size is set.
   The caller frees *out. Returns 0 on success, -1 if neither copy exists. */
int resolver_read(const char *mods_dir, const char *disc_dir, const char *rel_path,
                  uint8_t **out, size_t *size);

#endif
