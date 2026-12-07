#ifndef AM3D_CARD_SYNC_WAIT_H
#define AM3D_CARD_SYNC_WAIT_H

#include <stdint.h>

/* Poll card sync with a VSync deadline. Both output words must be writable. */
int32_t wait_for_card_sync(uint32_t frames, int32_t *command, int32_t *result);

#endif
