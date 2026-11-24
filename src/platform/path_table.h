#ifndef AM3D_PATH_TABLE_H
#define AM3D_PATH_TABLE_H

#include <stdint.h>

/* Look up one path in config/disc_files.tsv.
   Returns 1 and writes the table's lba and size when the path matches.
   Returns 0 when the path is absent. That is the value 0x8005c224 rejects:
   the oracle log's CdRead leaves are 1 (build/oracle-bnd.log line 49),
   and it has no missing-file open. CD_sync's -1 on line 6 is not this. */
int path_table_find(const char *tsv_path, const char *want, uint32_t *lba, uint32_t *size);

#endif
