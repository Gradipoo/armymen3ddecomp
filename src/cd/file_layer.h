#ifndef AM3D_FILE_LAYER_H
#define AM3D_FILE_LAYER_H

#include <stddef.h>
#include <stdint.h>

#include "guest_mem.h"

/* Guest words for the block at 0x800d89b8. Cleared for 0x14 bytes at
   0x8005bfa0. Fields are guest addresses or flags, never host pointers. */
typedef struct CdInitBlock {
    uint32_t word0;
    uint32_t status;
    guest_addr_t hook8;
    guest_addr_t data_hook;
    guest_addr_t ready_hook;
} CdInitBlock;

_Static_assert(sizeof(CdInitBlock) == 0x14, "init clear is 0x14 bytes");
_Static_assert(offsetof(CdInitBlock, status) == 4, "disk-ready bit lives at +4");
_Static_assert(offsetof(CdInitBlock, data_hook) == 0xc, "cb_data loads +0xc");
_Static_assert(offsetof(CdInitBlock, ready_hook) == 0x10, "ready trampoline loads +0x10");

/* One directory slot. The loop at 0x8005c274 steps by 12. */
typedef struct CdFileRec {
    uint32_t extent;
    uint32_t size;
    guest_addr_t name;
} CdFileRec;

_Static_assert(sizeof(CdFileRec) == 12, "cursor stride is 12");
_Static_assert(offsetof(CdFileRec, size) == 4, "size word");
_Static_assert(offsetof(CdFileRec, name) == 8, "name pointer word");

/* Guest block at 0x800e1508. The init at 0x800742e8 clears 0x80 bytes.
   Every field is a guest word. No host pointer is stored here. */
typedef struct CdFileState {
    uint32_t head[5];
    uint32_t count;
    uint32_t misses;
    uint32_t at1c;
    uint32_t at20;
    uint32_t flags;
    uint32_t at28;
    uint32_t limit;
    uint32_t at30;
    uint32_t at34;
    uint32_t cursor;
    uint32_t cursor_end;
    uint32_t pos;
    uint32_t at44;
    uint32_t slot48;
    uint32_t slot4c;
    uint32_t at50;
    uint32_t at54;
    uint32_t at58;
    guest_addr_t notify;
    uint32_t result60;
    uint32_t saved60;
    uint32_t at68;
    uint32_t lba_bytes;
    uint32_t at70;
    uint32_t tail[3];
} CdFileState;

_Static_assert(sizeof(CdFileState) == 0x80, "file state is 0x80 bytes");
_Static_assert(offsetof(CdFileState, count) == 0x14, "retry count");
_Static_assert(offsetof(CdFileState, misses) == 0x18, "miss count");
_Static_assert(offsetof(CdFileState, flags) == 0x24, "flag word 0x800e152c");
_Static_assert(offsetof(CdFileState, limit) == 0x2c, "ring limit");
_Static_assert(offsetof(CdFileState, cursor) == 0x38, "byte cursor");
_Static_assert(offsetof(CdFileState, pos) == 0x40, "setloc bytes");
_Static_assert(offsetof(CdFileState, slot48) == 0x48, "cleared by 0x8007420c");
_Static_assert(offsetof(CdFileState, notify) == 0x5c, "notify pointer");
_Static_assert(offsetof(CdFileState, result60) == 0x60, "command 16 result");
_Static_assert(offsetof(CdFileState, lba_bytes) == 0x6c, "byte position");

/* Bit 1 is half of the mask 6 that command 12 requires.
   Bit 2 is set at 0x80074200 when the byte count finishes.
   Bit 3 is set at 0x80074884 when the end falls outside the window.
   The other bits stay UNKNOWN_BIT_n. */
enum {
    CD_FLAG_UNKNOWN_BIT_0 = 1u << 0,
    CD_FLAG_BIT1 = 1u << 1,
    CD_FLAG_DATA_DONE = 1u << 2,
    CD_FLAG_PAST_WINDOW = 1u << 3,
    CD_FLAG_UNKNOWN_BIT_4 = 1u << 4,
    CD_FLAG_UNKNOWN_BIT_5 = 1u << 5,
    CD_FLAG_UNKNOWN_BIT_6 = 1u << 6
};

typedef struct CdOps {
    void *ctx;
    void (*clear)(void *ctx, void *dst, uint32_t n);
    void (*cd_init)(void *ctx);
    void (*set_sync)(void *ctx, guest_addr_t fn);
    void (*set_data)(void *ctx, guest_addr_t fn);
    void (*set_ready)(void *ctx, guest_addr_t fn);
    int (*control_b)(void *ctx, uint32_t cmd, const uint8_t *param);
    int (*disk_ready)(void *ctx, uint32_t mode);
    void (*int_to_pos)(void *ctx, uint32_t lba, uint8_t *dst);
    int (*mode_byte)(void *ctx);
    void (*wait)(void *ctx);
    int (*read)(void *ctx, uint32_t sectors, uint32_t dest, uint32_t mode);
    int (*read_sync)(void *ctx);
    int (*control)(void *ctx, uint32_t cmd, const uint8_t *param);
    int (*cd_sync)(void *ctx, uint32_t mode);
    void (*on_guest)(void *ctx, guest_addr_t fn, uint32_t a0, uint32_t a1);
    uint32_t (*take_name)(void *ctx, char *name);
    void (*prepare_read)(void *ctx);
    void (*command_error)(void *ctx, uint32_t code);
    void (*set_mode)(void *ctx, uint32_t mode);
    /* Runs guest flag writers between command 12 spins. Returns 0 when
       the host has no more callbacks. Does not write the wait register. */
    int (*pump)(void *ctx);
    void (*reset_window)(void *ctx);
    void (*start_read)(void *ctx);
    int (*issue_setloc)(void *ctx);
    void (*copy_window)(void *ctx, uint32_t *pos, uint32_t *dest, uint32_t *length);
} CdOps;

/* CD_getsector at 0x80083548 / 0x80083554. One block in the high half,
   the caller's word count in the low half. Other cb_data a1 values are
   not this word. */
uint32_t cd_getsector_bcr(uint32_t words);

/* 0x8005bf80. The block is 0x800d89b8. status is 0x800d89bc.
   0x8005bfec compares CdDiskReady with 2 and ORs bit 0 there.
   The platform call only returns the number. It does not write the word. */
void cd_init(CdInitBlock *block, CdOps *ops);

/* 0x8005c014. If bit 0 of 0x800d89bc is clear, returns 0 and does not
   call CdDiskReady. Otherwise returns 1 when CdDiskReady returns 2. */
int cd_poll_ready(const CdInitBlock *block, CdOps *ops);

/* 0x8005bdd0. Forwards a0 and a1. Does not read them. */
void cd_cb_data(const CdInitBlock *block, uint32_t a0, uint32_t a1, CdOps *ops);

/* 0x8005bdfc. Masks a0 to 8 bits, then forwards. */
void cd_cb_ready(const CdInitBlock *block, uint32_t a0, uint32_t a1, CdOps *ops);

/* 0x8005be28 and 0x8005be3c. Return the previous hook. */
guest_addr_t cd_set_hook8(CdInitBlock *block, guest_addr_t fn);
guest_addr_t cd_set_data_hook(CdInitBlock *block, guest_addr_t fn);
guest_addr_t cd_set_ready_hook(CdInitBlock *block, guest_addr_t fn);

/* 0x8005bda4. Masks a0 to 8 bits and forwards through hook8. */
void cd_cb_sync(const CdInitBlock *block, uint32_t a0, uint32_t a1, CdOps *ops);

/* 0x8005be64. Clears hook8 and bit 1 of 0x800d89bc. */
void cd_drop_pause(CdInitBlock *block);

/* 0x8005be9c. Sets the pause hook, sets bit 1, and issues command 9.
   A zero return from CdControl drops the pause bit. */
void cd_pause(CdInitBlock *block, CdOps *ops);

/* 0x8005bef8. While bit 1 is set, asks cd_sync. Returns
   CD_COMMAND12_HANG if the bit is still set after 8 tries. Does not
   clear the bit itself. */
int cd_service_pause(CdInitBlock *block, CdOps *ops);

/* 0x8005c1a0. Returns 1 only when Setloc is accepted, CdRead returns
   nonzero, and CdReadSync returns 0. */
int cd_read_sectors(uint32_t dest, uint32_t lba, uint32_t sectors, CdOps *ops);

/* 0x80074a90. Game byte 2 issues libcd command 6 and ORs 0x10 into flags
   when that command returns nonzero. flags is the word at 0x800e152c.
   The hook stored at +8 is 0x80074a50. */
void cd_command(CdInitBlock *block, uint32_t cmd, uint32_t *flags,
                uint32_t lba_word, CdOps *ops);

/* Words at 0x800d89d0. record is the pointer loaded by 0x8005c518.
   cursor is the word at 0x800d89d4. end is the word at 0x800d89d8. */
typedef struct CdDirBlock {
    uint32_t record;
    uint32_t cursor;
    uint32_t end;
} CdDirBlock;

_Static_assert(sizeof(CdDirBlock) == 12, "directory block is 12 bytes");
_Static_assert(offsetof(CdDirBlock, record) == 0, "0x800d89d0");
_Static_assert(offsetof(CdDirBlock, cursor) == 4, "0x800d89d4");
_Static_assert(offsetof(CdDirBlock, end) == 8, "0x800d89d8");

/* 0x8005c514. a0 is the sector buffer. flag is a1.
   Returns 1 when the path is in the table, or when record >= cursor
   so the loop does not run. Returns 0 when the path is absent, which
   is the CdRead-fail return. Does not issue a sector read.
   On a nonempty range it writes the saved cursor to record[0] and
   (cursor - saved) | 0x80000000 to record[1], matching 0x8005c784
   and 0x8005c798. A hit also writes the lba and size at the cursor
   slot and adds 12 to the cursor, matching 0x8005c254. */
int cd_walk_directory(CdDirBlock *block, uint32_t *record_words,
                      uint32_t *slot_words, uint32_t flag, const char *path,
                      const char *tsv);

/* 0x8005c254. Returns 0 when cursor+12 is not below end. On a record,
   writes the slot and sets *cursor_out to cursor+12. */
int cd_open_record(uint32_t cursor, uint32_t end, const uint8_t *rec,
                   CdFileRec *out, uint32_t *cursor_out, CdOps *ops);

/* 0x8005c11c. Passes 0xa0 to 0x8005c058. */
void cd_arm_read(CdOps *ops);

/* 0x800741b8. ORs bit 2, then clears bits 0 and 7 of the flag word. */
void cd_note_bytes(CdFileState *state, uint32_t cmd, CdOps *ops);

/* 0x80075198. Command 12 is the entry at 0x80075370.
   wait is the register loaded at 0x80075370. It is the caller's a1 to
   0x800635c0, saved as a2. A zero wait returns 0 when the flags are not
   ready. A nonzero wait repeats the flag test. The register is not a
   memory word and nothing clears it.    The loop ends when the flag word
   matches. pump runs between repeats. After 8 repeats that are still
   not ready, the function returns CD_COMMAND12_HANG and leaves the
   flag word and the wait register as they are. */
enum { CD_COMMAND12_HANG = 0xfffffffeu };

uint32_t cd_dispatch(CdFileState *state, uint32_t cmd, const uint32_t *args,
                     uint32_t saved_s0, CdOps *ops);

/* 0x80074bd4. Aligns the position to the 2048-byte window, stores the
   double-buffer fields, and updates CD_FLAG_PAST_WINDOW. */
uint32_t cd_queue_window(CdFileState *state, uint32_t pos, uint32_t dest,
                         uint32_t length, uint32_t end, guest_addr_t notify,
                         uint32_t sixth, CdOps *ops);

/* 0x80074da8. Copies a span that falls inside the window and queues the
   next window when the end is outside it. */
uint32_t cd_read_span(CdFileState *state, uint32_t pos, uint32_t dest,
                      uint32_t length, guest_addr_t done, CdOps *ops);

#endif
