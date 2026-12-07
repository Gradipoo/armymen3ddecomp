#include "card_sync_wait.h"
#include "../platform/platform_api.h"

int32_t wait_for_card_sync(uint32_t frames, int32_t *command, int32_t *result)
{
    uint32_t deadline = (uint32_t)VSync(-1) + 1u + frames;
    int32_t status;
    do {
        status = MemCardSync(1, command, result);
    } while (status == 0 && (uint32_t)VSync(-1) < deadline);

    if (status != 1) {
        *command = 0;
        *result = -1;
    }
    /* The retail function leaves -1 in v0 on either path. */
    return -1;
}
