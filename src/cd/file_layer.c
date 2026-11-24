#include "file_layer.h"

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
