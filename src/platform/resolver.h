#ifndef AM3D_RESOLVER_H
#define AM3D_RESOLVER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Read one loose file. mods_dir is tried first, then disc_dir.
   On success the bytes are malloc'd into *out and *size is set.
   The caller frees *out. Returns 0 on success, -1 if neither copy exists. */
int resolver_read(const char *mods_dir, const char *disc_dir, const char *rel_path,
                  uint8_t **out, size_t *size);

/* Hash the resolved files in order. Each entry is the ASCII name, an 8-byte
   little-endian length, then the bytes. mods_dir wins per file.
   out_hex is 64 lowercase hex digits and a NUL. Returns 0, or -1 if a file
   is missing. */
int resolver_hash(const char *mods_dir, const char *disc_dir,
                  const char *const *rel_paths, size_t count, char out_hex[65]);

#ifdef __cplusplus
}
#endif

#endif
