// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80019074.hpp"

int main() {
    const am3d::exe::Call80019074Result end =
        am3d::exe::call_80019074(0x3ab8cu, 0x22bb7u, 0xe80u, 0x1b4f, static_cast<std::int16_t>(0xfb2a),
                                 static_cast<std::int16_t>(0xfc1a));
    if (end.at_64 != 0x3c6dbu || end.at_68 != 0x226e1u || end.at_6c != 0xa9au ||
        end.x_delta != 0x1b4fu) {
        return 1;
    }
    const am3d::exe::Call80019074Result start =
        am3d::exe::call_80019074(0x3ab8cu, 0x22bb7u, 0xe80u, 0x4df, static_cast<std::int16_t>(0xe470),
                                 static_cast<std::int16_t>(0xff04));
    if (start.at_64 != 0x3b06bu || start.at_68 != 0x21027u || start.at_6c != 0xd84u) {
        return 2;
    }
    return 0;
}
