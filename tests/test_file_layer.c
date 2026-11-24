#include "file_layer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int sync_done(void *ctx, uint32_t mode)
{
    (void)ctx;
    (void)mode;
    return 2;
}

static int pump_idle(void *ctx)
{
    (void)ctx;
    return 1;
}

static int pump_set_ready(void *ctx)
{
    CdFileState *state = ctx;
    state->flags |= CD_FLAG_DATA_DONE;
    return 1;
}

static int fail(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    return 1;
}

enum { LOG_N = 16 };

typedef struct Log {
    int n;
    char line[LOG_N][64];
    int disk_ready;
    int read_ret;
    int sync_ret;
    int control_ret;
    int mode;
    char taken[16];
    int errors;
} Log;

static void add(Log *log, const char *s)
{
    if (log->n < LOG_N)
        snprintf(log->line[log->n], sizeof log->line[0], "%s", s);
    log->n++;
}

static void clear_fn(void *ctx, void *dst, uint32_t n)
{
    (void)ctx;
    memset(dst, 0, n);
}

static void cd_init_fn(void *ctx)
{
    add(ctx, "CdInit");
}

static void set_sync(void *ctx, guest_addr_t fn)
{
    char buf[64];
    snprintf(buf, sizeof buf, "CdSyncCallback %08x", fn);
    add(ctx, buf);
}

static void set_data(void *ctx, guest_addr_t fn)
{
    char buf[64];
    snprintf(buf, sizeof buf, "CdDataCallback %08x", fn);
    add(ctx, buf);
}

static void set_ready(void *ctx, guest_addr_t fn)
{
    char buf[64];
    snprintf(buf, sizeof buf, "CdReadyCallback %08x", fn);
    add(ctx, buf);
}

static int control_b(void *ctx, uint32_t cmd, const uint8_t *param)
{
    char buf[64];
    (void)param;
    snprintf(buf, sizeof buf, "CdControlB %u", cmd);
    add(ctx, buf);
    return 1;
}

static int disk_ready(void *ctx, uint32_t mode)
{
    Log *log = ctx;
    char buf[64];
    snprintf(buf, sizeof buf, "CdDiskReady %u", mode);
    add(log, buf);
    return log->disk_ready;
}

static void int_to_pos(void *ctx, uint32_t lba, uint8_t *dst)
{
    (void)ctx;
    dst[0] = (uint8_t)lba;
    dst[1] = 0;
    dst[2] = 0;
    dst[3] = 0;
}

static int mode_byte(void *ctx)
{
    return ((Log *)ctx)->mode;
}

static void wait_fn(void *ctx)
{
    add(ctx, "wait");
}

static int read_fn(void *ctx, uint32_t sectors, uint32_t dest, uint32_t mode)
{
    Log *log = ctx;
    char buf[64];
    snprintf(buf, sizeof buf, "CdRead %u %08x %02x", sectors, dest, mode);
    add(log, buf);
    return log->read_ret;
}

static int read_sync(void *ctx)
{
    Log *log = ctx;
    add(log, "CdReadSync");
    return log->sync_ret;
}

static int control_fn(void *ctx, uint32_t cmd, const uint8_t *param)
{
    Log *log = ctx;
    char buf[64];
    (void)param;
    snprintf(buf, sizeof buf, "CdControl %u", cmd);
    add(log, buf);
    return log->control_ret;
}

static void on_guest(void *ctx, guest_addr_t fn, uint32_t a0, uint32_t a1)
{
    char buf[64];
    snprintf(buf, sizeof buf, "guest %08x %08x %08x", fn, a0, a1);
    add(ctx, buf);
}

static uint32_t take_name(void *ctx, char *name)
{
    Log *log = ctx;
    snprintf(log->taken, sizeof log->taken, "%s", name);
    return 0x800e2000u;
}

static void prepare_read(void *ctx)
{
    add(ctx, "prepare");
}

static void command_error(void *ctx, uint32_t code)
{
    char buf[64];
    ((Log *)ctx)->errors++;
    snprintf(buf, sizeof buf, "error %u", code);
    add(ctx, buf);
}

static CdOps ops_of(Log *log)
{
    CdOps ops;
    memset(&ops, 0, sizeof ops);
    ops.ctx = log;
    ops.clear = clear_fn;
    ops.cd_init = cd_init_fn;
    ops.set_sync = set_sync;
    ops.set_data = set_data;
    ops.set_ready = set_ready;
    ops.control_b = control_b;
    ops.disk_ready = disk_ready;
    ops.int_to_pos = int_to_pos;
    ops.mode_byte = mode_byte;
    ops.wait = wait_fn;
    ops.read = read_fn;
    ops.read_sync = read_sync;
    ops.control = control_fn;
    ops.on_guest = on_guest;
    ops.take_name = take_name;
    ops.prepare_read = prepare_read;
    ops.command_error = command_error;
    return ops;
}

static int expect_line(const Log *log, int i, const char *want)
{
    if (i >= log->n || strcmp(log->line[i], want) != 0) {
        fprintf(stderr, "line %d got '%s' want '%s'\n", i,
                i < log->n ? log->line[i] : "(none)", want);
        return 1;
    }
    return 0;
}

static int log_has(const char *path, const char *needle)
{
    FILE *f = fopen(path, "r");
    char buf[256];
    if (!f)
        return 0;
    while (fgets(buf, sizeof buf, f)) {
        if (strstr(buf, needle)) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

static void put_name(uint8_t *rec, const char *name)
{
    size_t n = strlen(name);
    memset(rec, 0, 48);
    rec[0] = 48;
    rec[2] = 0x1b;
    rec[3] = 0x02;
    rec[10] = 0x00;
    rec[11] = 0x08;
    rec[0x20] = (uint8_t)n;
    memcpy(rec + 0x21, name, n);
}

int main(void)
{
    Log log;
    CdOps ops;
    CdInitBlock block;
    CdFileRec rec_out;
    uint32_t cursor = 0x10;
    uint32_t next = 0;
    uint32_t flags = 0;
    CdFileState state;
    uint8_t rec[48];
    const char *oracle = "build/oracle-bnd.log";

    if (cd_getsector_bcr(0x200) != 0x00010200u)
        return fail("bcr 2048");
    if (cd_getsector_bcr(3) != 0x00010003u)
        return fail("bcr 12");
    if (cd_getsector_bcr(0x3000) != 0x00013000u)
        return fail("bcr third");

    memset(&log, 0, sizeof log);
    log.disk_ready = 2;
    ops = ops_of(&log);
    cd_init(&block, &ops);
    if (expect_line(&log, 0, "CdInit"))
        return 1;
    if (expect_line(&log, 1, "CdSyncCallback 8005bda4"))
        return 1;
    if (expect_line(&log, 2, "CdDataCallback 8005bdd0"))
        return 1;
    if (expect_line(&log, 3, "CdReadyCallback 8005bdfc"))
        return 1;
    if (expect_line(&log, 4, "CdControlB 1"))
        return 1;
    if (expect_line(&log, 5, "CdDiskReady 1"))
        return 1;
    if ((block.status & 1u) == 0)
        return fail("ready bit 0x800d89bc");
    if (cd_poll_ready(&block, &ops) != 1)
        return fail("poll ready");

    log.n = 0;
    block.data_hook = 0x80074a50u;
    cd_cb_data(&block, 0x1f8010f4u, cd_getsector_bcr(0x200), &ops);
    if (expect_line(&log, 0, "guest 80074a50 1f8010f4 00010200"))
        return 1;
    log.n = 0;
    block.ready_hook = 0x8005c000u;
    cd_cb_ready(&block, 0x102, 0, &ops);
    if (expect_line(&log, 0, "guest 8005c000 00000002 00000000"))
        return 1;

    log.n = 0;
    log.mode = 0x80;
    log.read_ret = 1;
    log.sync_ret = 0;
    if (cd_read_sectors(0x800e54e0u, 166, 1, &ops) != 1)
        return fail("read ok");
    if (expect_line(&log, 0, "CdControlB 2"))
        return 1;
    if (expect_line(&log, 1, "CdRead 1 800e54e0 80"))
        return 1;
    if (expect_line(&log, 2, "CdReadSync"))
        return 1;
    log.read_ret = 0;
    if (cd_read_sectors(0x800e54e0u, 166, 1, &ops) != 0)
        return fail("read reject");

    log.n = 0;
    log.control_ret = 1;
    log.errors = 0;
    cd_command(&block, 2, &flags, 166u << 11, &ops);
    if ((flags & 0x10u) == 0)
        return fail("flag 0x10");
    if (block.hook8 != 0x80074a50u)
        return fail("hook");
    if (log.errors != 0)
        return fail("error on success");
    if (expect_line(&log, 1, "CdControl 6"))
        return 1;

    put_name(rec, "MISSION.INI");
    log.n = 0;
    if (cd_open_record(cursor, cursor + 24, rec, &rec_out, &next, &ops) != 1)
        return fail("open");
    if (rec_out.extent != 0x21b || rec_out.size != 0x800)
        return fail("extent");
    if (strcmp(log.taken, "MISSION.INI") != 0)
        return fail(log.taken);
    if (next != cursor + 12)
        return fail("cursor");
    if (cd_open_record(next, next, rec, &rec_out, &next, &ops) != 0)
        return fail("end");

    if (!log_has(oracle, "CdSyncCallback enter pc 80081a40 a0 8005bda4"))
        return fail("oracle sync");
    if (!log_has(oracle, "CdDataCallback enter pc 80081e84 a0 8005bdd0"))
        return fail("oracle data");
    if (!log_has(oracle, "CdReadyCallback enter pc 80081a54 a0 8005bdfc"))
        return fail("oracle ready");
    if (!log_has(oracle, "CdControlB enter pc 80081cd8 a0 00000001"))
        return fail("oracle control");
    if (!log_has(oracle, "CdDiskReady leave v0 00000002"))
        return fail("oracle ready leave");
    if (!log_has(oracle, "CdRead enter pc 80083f0c a0 00000001 a1 800e54e0 a2 00000080"))
        return fail("oracle read");
    if (!log_has(oracle, "CdReadSync leave v0 00000000"))
        return fail("oracle sync leave");
    if (!log_has(oracle, "a1 00013000"))
        return fail("oracle third bcr");

    /* build/g3-file-read.log line 163: flags 00000013, command 12, return 0.
       Line 165 is skip ret 00000000. */
    memset(&state, 0, sizeof state);
    state.flags = 0x13;
    if (!log_has("build/g3-file-read.log", "cmd12 flags 00000013 masked 00000002"))
        return fail("log cmd12");
    if (!log_has("build/oracle-trace-run.log", "dev jalr 80075198 a0 80010bb4 a1 02808800"))
        return fail("log jalr");
    if (cd_dispatch(&state, 12, 0, 0, 0) != 0)
        return fail("cmd 12 flags 13");
    state.flags = 0x1f;
    if (cd_dispatch(&state, 12, 0, 0, 0) != 1)
        return fail("cmd 12 flags 1f");
    state.flags = 0;
    if (cd_dispatch(&state, 12, 0, 0, 0) != 0)
        return fail("cmd 12 bit0");
    {
        uint32_t wait_arg = 1;
        void *saved = ops.ctx;
        ops.ctx = &state;
        ops.pump = pump_set_ready;
        state.flags = CD_FLAG_UNKNOWN_BIT_0 | CD_FLAG_BIT1;
        if (cd_dispatch(&state, 12, &wait_arg, 0, &ops) != 1)
            return fail("cmd 12 wait");
        if (wait_arg != 1)
            return fail("wait forced");
        ops.ctx = saved;
        ops.pump = 0;
        state.flags = CD_FLAG_UNKNOWN_BIT_0 | CD_FLAG_BIT1;
        wait_arg = 1;
        ops.pump = pump_idle;
        if (cd_dispatch(&state, 12, &wait_arg, 0, &ops) != CD_COMMAND12_HANG)
            return fail("cmd 12 hang");
        if (state.flags != (CD_FLAG_UNKNOWN_BIT_0 | CD_FLAG_BIT1) || wait_arg != 1)
            return fail("hang forced");
        ops.ctx = saved;
        ops.pump = 0;
    }
    state.flags = 0x1f;
    if (cd_queue_window(&state, 0x100, 0, 0x10, 0x20, 0, 0, 0) != 1)
        return fail("window ret");
    if (state.flags != 0x13)
        return fail("past window clear");
    state.flags = 0x07;
    cd_queue_window(&state, 0, 0, 0x100, 0x100, 0, 1, 0);
    if ((state.flags & CD_FLAG_PAST_WINDOW) == 0)
        return fail("past window set");
    state.flags = 0;
    cd_note_bytes(&state, 2, &ops);
    if ((state.flags & CD_FLAG_DATA_DONE) == 0)
        return fail("bit2");
    if ((state.flags & CD_FLAG_UNKNOWN_BIT_0) != 0)
        return fail("bit0 cleared");

    {
        CdDirBlock dir;
        uint32_t recw[2];
        uint32_t slot[3];
        memset(&dir, 0, sizeof dir);
        dir.record = 0x20;
        dir.cursor = 0x10;
        if (cd_walk_directory(&dir, recw, slot, 0, "DATA/ALP1.MIS",
                              "config/disc_files.tsv") != 1)
            return fail("empty walk");
        dir.cursor = 0x30;
        memset(recw, 0, sizeof recw);
        memset(slot, 0, sizeof slot);
        if (cd_walk_directory(&dir, recw, slot, 1, "DATA/ALP1.MIS",
                              "config/disc_files.tsv") != 1)
            return fail("walk hit");
        if (slot[0] != 21785u || slot[1] != 2737u || dir.cursor != 0x3c)
            return fail("walk slot");
        if (recw[0] != 0x30 || recw[1] != (12u | 0x80000000u))
            return fail("walk record");
        dir.cursor = 0x30;
        if (cd_walk_directory(&dir, recw, slot, 0, "DATA/NO_SUCH.BIN",
                              "config/disc_files.tsv") != 0)
            return fail("walk miss");
    }
    /* Walker sector reads (ra 8005c1d4, 8005c224, 8005c238) are by design.
       The next game enter is line 377, CdDiskReady from 0x8005c040. */
    {
        FILE *f = fopen(oracle, "r");
        char buf[256];
        int n = 0;
        int saw = 0;
        if (!f)
            return fail("oracle open");
        while (fgets(buf, sizeof buf, f)) {
            n++;
            if (n == 377 && strstr(buf, "CdDiskReady enter") &&
                strstr(buf, "ra 8005c040"))
                saw = 1;
        }
        fclose(f);
        if (!saw)
            return fail("next mismatch");
    }

    memset(&block, 0, sizeof block);
    block.hook8 = 0x80074a50u;
    log.n = 0;
    cd_cb_sync(&block, 0x102, 0, &ops);
    if (expect_line(&log, 0, "guest 80074a50 00000002 00000000"))
        return 1;
    log.control_ret = 0;
    cd_pause(&block, &ops);
    if ((block.status & 2u) != 0)
        return fail("pause kept");
    log.control_ret = 1;
    cd_pause(&block, &ops);
    if ((block.status & 2u) == 0)
        return fail("pause bit");
    ops.cd_sync = sync_done;
    if (cd_service_pause(&block, &ops) != 0)
        return fail("service pause");
    if ((block.status & 2u) != 0)
        return fail("pause clear");

    printf("file layer ok\n");
    return 0;
}
