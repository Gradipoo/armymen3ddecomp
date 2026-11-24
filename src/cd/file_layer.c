#include "file_layer.h"

#include "path_table.h"

#include <string.h>

uint32_t cd_getsector_bcr(uint32_t words)
{
    return words | (1u << 16);
}

void cd_init(CdInitBlock *block, CdOps *ops)
{
    ops->clear(ops->ctx, block, 0x14);
    ops->cd_init(ops->ctx);
    ops->set_sync(ops->ctx, 0x8005bda4u);
    ops->set_data(ops->ctx, 0x8005bdd0u);
    ops->set_ready(ops->ctx, 0x8005bdfcu);
    ops->control_b(ops->ctx, 1, 0);
    if (ops->disk_ready(ops->ctx, 1) == 2)
        block->status |= 1u;
}

int cd_poll_ready(const CdInitBlock *block, CdOps *ops)
{
    int ready;
    if ((block->status & 1u) == 0)
        return 0;
    ready = ops->disk_ready(ops->ctx, 1);
    return (ready ^ 2) == 0;
}

void cd_cb_data(const CdInitBlock *block, uint32_t a0, uint32_t a1, CdOps *ops)
{
    if (block->data_hook == 0)
        return;
    ops->on_guest(ops->ctx, block->data_hook, a0, a1);
}

void cd_cb_ready(const CdInitBlock *block, uint32_t a0, uint32_t a1, CdOps *ops)
{
    if (block->ready_hook == 0)
        return;
    ops->on_guest(ops->ctx, block->ready_hook, a0 & 0xffu, a1);
}

guest_addr_t cd_set_hook8(CdInitBlock *block, guest_addr_t fn)
{
    guest_addr_t prev = block->hook8;
    block->hook8 = fn;
    return prev;
}

guest_addr_t cd_set_data_hook(CdInitBlock *block, guest_addr_t fn)
{
    guest_addr_t prev = block->data_hook;
    block->data_hook = fn;
    return prev;
}

guest_addr_t cd_set_ready_hook(CdInitBlock *block, guest_addr_t fn)
{
    guest_addr_t prev = block->ready_hook;
    block->ready_hook = fn;
    return prev;
}

void cd_cb_sync(const CdInitBlock *block, uint32_t a0, uint32_t a1, CdOps *ops)
{
    if (block->hook8 == 0 || !ops->on_guest)
        return;
    ops->on_guest(ops->ctx, block->hook8, a0 & 0xffu, a1);
}

void cd_drop_pause(CdInitBlock *block)
{
    block->hook8 = 0;
    block->status &= ~2u;
}

void cd_pause(CdInitBlock *block, CdOps *ops)
{
    int result;
    cd_set_hook8(block, 0x8005be64u);
    block->status |= 2u;
    result = ops->control(ops->ctx, 9, 0);
    if (result == 0)
        cd_drop_pause(block);
}

int cd_service_pause(CdInitBlock *block, CdOps *ops)
{
    int spins = 0;
    while (block->status & 2u) {
        int value;
        if (spins >= 8 || !ops->cd_sync)
            return CD_COMMAND12_HANG;
        spins += 1;
        value = ops->cd_sync(ops->ctx, 1);
        if (value == 2 || value == 5)
            cd_drop_pause(block);
    }
    return 0;
}

int cd_read_sectors(uint32_t dest, uint32_t lba, uint32_t sectors, CdOps *ops)
{
    uint8_t pos[4];
    int ok;

    ops->int_to_pos(ops->ctx, lba, pos);
    if (ops->control_b(ops->ctx, 2, pos) == 0)
        return 0;
    if ((ops->mode_byte(ops->ctx) & 0x80) == 0) {
        ops->wait(ops->ctx);
        ops->wait(ops->ctx);
        ops->wait(ops->ctx);
        ops->wait(ops->ctx);
    }
    if (ops->read(ops->ctx, sectors, dest, 0x80) == 0)
        return 0;
    ok = ops->read_sync(ops->ctx) == 0;
    return ok;
}

void cd_command(CdInitBlock *block, uint32_t cmd, uint32_t *flags,
                uint32_t lba_word, CdOps *ops)
{
    uint8_t pos[4];

    if ((cmd & 0xffu) == 2) {
        ops->prepare_read(ops->ctx);
        cd_set_hook8(block, 0x80074a50u);
        ops->int_to_pos(ops->ctx, lba_word >> 11, pos);
        if (ops->control(ops->ctx, 6, pos) != 0) {
            *flags |= 0x10u;
            return;
        }
        ops->command_error(ops->ctx, 5);
        return;
    }
    ops->command_error(ops->ctx, cmd & 0xffu);
}

static void cd_copy_name(const uint8_t *rec, char *name)
{
    uint32_t nlen = rec[0x20];
    uint32_t base = 0;
    uint32_t ext = 0;
    uint32_t seen = 0;
    uint32_t i = 0;
    uint32_t pos = 0;
    const uint8_t *p = rec + 0x21;

    memset(name, 0, 16);
    if (nlen == 0) {
        name[0] = 0;
        return;
    }
    while (i < nlen) {
        uint8_t ch = *p++;
        int sch = (int8_t)ch;
        i++;
        if (sch == 0) {
            i = nlen + 1;
            break;
        }
        if (sch == ';')
            break;
        if (sch == '.') {
            seen = 1;
            name[pos++] = (char)ch;
            base++;
            continue;
        }
        if (seen) {
            if (ext < 3) {
                name[base + ext] = (char)ch;
                ext++;
            }
            continue;
        }
        if (base < 8) {
            name[pos++] = (char)ch;
            base++;
        }
    }
    name[base + ext] = 0;
}

int cd_walk_directory(CdDirBlock *block, uint32_t *record_words,
                      uint32_t *slot_words, uint32_t flag, const char *path,
                      const char *tsv)
{
    uint32_t saved;
    uint32_t lba = 0;
    uint32_t size = 0;
    int found;

    (void)flag;
    if (block->record >= block->cursor)
        return 1;
    saved = block->cursor;
    found = path_table_find(tsv, path, &lba, &size);
    if (found && slot_words) {
        slot_words[0] = lba;
        slot_words[1] = size;
        block->cursor += 12u;
    }
    if (record_words) {
        record_words[0] = saved;
        record_words[1] = (block->cursor - saved) | 0x80000000u;
    }
    return found ? 1 : 0;
}

int cd_open_record(uint32_t cursor, uint32_t end, const uint8_t *rec,
                   CdFileRec *out, uint32_t *cursor_out, CdOps *ops)
{
    char name[16];
    uint32_t size;

    if (cursor + 12 >= end)
        return 0;
    out->extent = (uint32_t)rec[2] | ((uint32_t)rec[3] << 8) |
                  ((uint32_t)rec[4] << 16) | ((uint32_t)rec[5] << 24);
    size = (uint32_t)rec[10] | ((uint32_t)rec[11] << 8) |
           ((uint32_t)rec[12] << 16) | ((uint32_t)rec[13] << 24);
    if (rec[0x19] & 2u)
        size |= 0xc0000000u;
    out->size = size;
    cd_copy_name(rec, name);
    out->name = ops->take_name(ops->ctx, name);
    *cursor_out = cursor + 12;
    return 1;
}

void cd_arm_read(CdOps *ops)
{
    if (ops->set_mode)
        ops->set_mode(ops->ctx, 0xa0);
}

void cd_note_bytes(CdFileState *state, uint32_t cmd, CdOps *ops)
{
    guest_addr_t fn;
    uint32_t saved;

    cmd &= 0xffu;
    if (cmd != 2)
        state->misses += 1u;
    state->flags |= CD_FLAG_DATA_DONE;
    fn = state->notify;
    saved = state->result60;
    state->slot48 = 0;
    state->slot4c = 0;
    state->notify = 0;
    state->saved60 = saved;
    state->flags &= ~0x81u;
    if (fn != 0 && ops->on_guest)
        ops->on_guest(ops->ctx, fn, state->at20, cmd == 2 ? 1u : 0u);
}

static int cd_command12_ready(const CdFileState *state)
{
    return (state->flags & 6u) == 6u &&
           (state->flags & CD_FLAG_UNKNOWN_BIT_6) == 0;
}

uint32_t cd_dispatch(CdFileState *state, uint32_t cmd, const uint32_t *args,
                     uint32_t saved_s0, CdOps *ops)
{
    if ((state->flags & CD_FLAG_UNKNOWN_BIT_0) == 0)
        return 0;
    if (cmd >= 0x11u)
        return 0;
    if (cmd == 12) {
        uint32_t wait = args ? args[0] : 0;
        uint32_t spins = 0;
        for (;;) {
            if (cd_command12_ready(state))
                return 1;
            if (wait == 0)
                return 0;
            if (spins >= 8u)
                return CD_COMMAND12_HANG;
            spins += 1u;
            if (!ops || !ops->pump || !ops->pump(ops->ctx))
                return CD_COMMAND12_HANG;
        }
    }
    if (cmd == 16) {
        if ((state->flags & 6u) == 6u)
            return 0;
        return state->result60;
    }
    if (cmd == 4 || cmd == 7)
        return 1;
    if (cmd == 3 || cmd == 6 || cmd == 8 || cmd == 11 || cmd == 14 || cmd == 15)
        return 0;
    if (cmd == 0 && args) {
        state->at20 = args[0];
        return 1;
    }
    return saved_s0;
}

uint32_t cd_queue_window(CdFileState *state, uint32_t pos, uint32_t dest,
                         uint32_t length, uint32_t end, guest_addr_t notify,
                         uint32_t sixth, CdOps *ops)
{
    int bit6 = (state->flags >> 6) & 1;
    uint32_t aligned = pos & ~0x7ffu;
    uint32_t off = pos & 0x7ffu;
    uint32_t room;
    uint32_t result = 1;

    if ((state->flags & 6u) != 6u && ops && ops->start_read)
        ops->start_read(ops->ctx);
    if (aligned != state->cursor_end && bit6 == 0 && ops && ops->reset_window)
        ops->reset_window(ops->ctx);
    room = 0x800u - off;
    state->at58 = room;
    if ((int32_t)length < (int32_t)room)
        state->at58 = length;
    state->slot4c = dest;
    state->at50 = end;
    state->at54 = off;
    state->notify = notify;
    state->lba_bytes = aligned;
    state->result60 = end - length;
    if (state->flags & CD_FLAG_PAST_WINDOW) {
        state->flags &= ~0x0cu;
        if (bit6)
            state->flags |= 0x44u;
        return 1;
    }
    if (!((state->flags & 6u) == 6u && (state->flags & 0x48u) == 0) &&
        ops && ops->start_read)
        ops->start_read(ops->ctx);
    state->flags &= ~0x2cu;
    if (bit6)
        state->flags |= 0x44u;
    else if (sixth)
        state->flags |= 0x0cu;
    if (ops && ops->issue_setloc)
        result = (uint32_t)ops->issue_setloc(ops->ctx);
    return result;
}

uint32_t cd_read_span(CdFileState *state, uint32_t pos, uint32_t dest,
                      uint32_t length, guest_addr_t done, CdOps *ops)
{
    uint32_t end = pos + length;
    uint32_t left = length;
    uint32_t result = 1;

    if ((state->flags & CD_FLAG_UNKNOWN_BIT_0) == 0) {
        if (done && ops && ops->on_guest)
            ops->on_guest(ops->ctx, done, state->at20, 0);
        return 0;
    }
    if (!(pos < state->cursor) && pos < state->cursor_end && length != 0 &&
        ops && ops->copy_window)
        ops->copy_window(ops->ctx, &pos, &dest, &left);
    state->flags &= ~0x101u;
    if (left != 0)
        result = cd_queue_window(state, pos, dest, left, end, done, 0, ops);
    if (left == 0) {
        state->at68 = end;
        if (length != 0)
            state->head[0] += 1u;
        state->flags |= CD_FLAG_DATA_DONE;
        if (done && ops && ops->on_guest) {
            state->result60 = length;
            state->saved60 = length;
            ops->on_guest(ops->ctx, done, state->at20, 1);
        }
        if ((state->flags & 6u) == 6u && (state->flags & 0x48u) == 0 &&
            (state->flags & CD_FLAG_PAST_WINDOW) == 0) {
            uint32_t window = state->cursor;
            if (!(end < window) && end >= window + 0x800u &&
                state->cursor != state->cursor_end)
                cd_queue_window(state, state->cursor_end, 0, 0x800u, 0x800u, 0, 1, ops);
        }
        return result;
    }
    if (left != length)
        state->head[2] += 1u;
    else
        state->head[1] += 1u;
    return result;
}
