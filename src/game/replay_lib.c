#include "replay_lib.h"

#include <stdio.h>
#include <string.h>

#define REPLAY_LIB_MAX 64

static ReplayLib g_calls[REPLAY_LIB_MAX];
static int g_count;
static int g_index;
static char g_error[160];

typedef struct ReplayWord {
    uint32_t guest;
    int32_t *host;
} ReplayWord;

static ReplayWord g_card_words[2];

void replay_lib_reset(void)
{
    g_count = 0;
    g_index = 0;
    g_error[0] = 0;
    memset(g_card_words, 0, sizeof g_card_words);
}

int replay_lib_push(const ReplayLib *call)
{
    if (g_count >= REPLAY_LIB_MAX)
        return 0;
    g_calls[g_count++] = *call;
    return 1;
}

int replay_lib_add_out(uint32_t guest, uint32_t word)
{
    if (g_count == 0)
        return 0;
    ReplayLib *call = &g_calls[g_count - 1];
    if (call->nout >= 2)
        return 0;
    call->out[call->nout++] = (ReplayOut){guest, word};
    return 1;
}

void replay_lib_bind_card_words(uint32_t command_guest, int32_t *command,
                                uint32_t result_guest, int32_t *result)
{
    g_card_words[0] = (ReplayWord){command_guest, command};
    g_card_words[1] = (ReplayWord){result_guest, result};
}

static const ReplayLib *replay_lib_take(uint32_t target, const uint32_t *arg, int nargs)
{
    if (g_error[0])
        return NULL;
    if (g_index >= g_count) {
        snprintf(g_error, sizeof g_error, "extra call %08x", target);
        return NULL;
    }
    const ReplayLib *call = &g_calls[g_index++];
    if (call->target != target) {
        snprintf(g_error, sizeof g_error, "call expected %08x actual %08x",
                 call->target, target);
        return NULL;
    }
    for (int i = 0; i < nargs; i++) {
        if (arg[i] != call->arg[i]) {
            snprintf(g_error, sizeof g_error, "arg%d expected %08x actual %08x",
                     i, call->arg[i], arg[i]);
            return NULL;
        }
    }
    return call;
}

int replay_lib_ok(void)
{
    if (g_error[0])
        return 0;
    if (g_index != g_count) {
        snprintf(g_error, sizeof g_error, "missing call %08x", g_calls[g_index].target);
        return 0;
    }
    return 1;
}

const char *replay_lib_error(void)
{
    return g_error;
}

int32_t VSync(int32_t mode)
{
    uint32_t arg = (uint32_t)mode;
    const ReplayLib *call = replay_lib_take(0x8008549Cu, &arg, 1);
    if (!call)
        return -1;
    if (call->nout != 0) {
        snprintf(g_error, sizeof g_error, "unexpected VSync output");
        return -1;
    }
    return (int32_t)call->v0;
}

static int card_word_binding(const int32_t *word)
{
    for (int i = 0; i < 2; i++) {
        if (word && word == g_card_words[i].host)
            return i;
    }
    return -1;
}

int32_t MemCardSync(int32_t mode, int32_t *cmds, int32_t *result)
{
    int command_binding = card_word_binding(cmds);
    int result_binding = card_word_binding(result);
    if (command_binding < 0 || result_binding < 0 || command_binding == result_binding) {
        snprintf(g_error, sizeof g_error, "MemCardSync output words are not separately bound");
        return -1;
    }
    uint32_t arg[] = {(uint32_t)mode, g_card_words[command_binding].guest,
                      g_card_words[result_binding].guest};
    const ReplayLib *call = replay_lib_take(0x8008EF2Cu, arg, 3);
    if (!call)
        return -1;
    if (call->nout != 2) {
        snprintf(g_error, sizeof g_error, "missing MemCardSync output word");
        return -1;
    }
    int binding[2];
    for (int i = 0; i < 2; i++) {
        uint32_t guest = call->out[i].guest;
        if (guest == arg[1])
            binding[i] = command_binding;
        else if (guest == arg[2])
            binding[i] = result_binding;
        else {
            snprintf(g_error, sizeof g_error, "unexpected MemCardSync output address %08x", guest);
            return -1;
        }
    }
    if (binding[0] == binding[1]) {
        snprintf(g_error, sizeof g_error, "duplicate MemCardSync output address %08x",
                 call->out[0].guest);
        return -1;
    }
    for (int i = 0; i < 2; i++)
        memcpy(g_card_words[binding[i]].host, &call->out[i].word, sizeof call->out[i].word);
    return (int32_t)call->v0;
}
