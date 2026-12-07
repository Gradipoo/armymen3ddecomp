#include "bk_prefix.h"

bool parse_bk_prefix(const int8_t *name, uint32_t *selector)
{
    if (name[3] == ':' && name[0] == 'b' && name[1] == 'k') {
        *selector = (uint32_t)((name[2] - '0') * 16);
        return true;
    }
    if (name[4] == ':' && name[0] == 'b' && name[1] == 'k') {
        uint32_t high = (uint32_t)((name[2] - '0') * 16);
        uint32_t low = (uint32_t)(name[3] - '0');
        *selector = high | low;
        return true;
    }
    return false;
}
