#ifndef AM3D_PATH_TABLE_H
#define AM3D_PATH_TABLE_H

#include <stdint.h>

/* Look up one path in config/disc_files.tsv.
   Returns 1 and writes the table's lba and size when the path matches.
   Returns 0 when the path is absent. ASSUMED: that 0 is this function's
   own miss, not a return the game was seen to use. 0x8005c224 rejects a
   CdRead of 0. The caller chain after that reject is in docs/cd_layer.md. */
int path_table_find(const char *tsv_path, const char *want, uint32_t *lba, uint32_t *size);

#endif
