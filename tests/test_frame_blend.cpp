// SPDX-License-Identifier: GPL-3.0-or-later
#include "frame_blend.hpp"

#include <cstdint>
#include <cstdio>
#include <vector>

using namespace am3d::platform;

namespace {

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_frame_blend: %s\n", what);
    return code;
}

std::uint32_t xy(int x, int y) { return (std::uint32_t(std::uint16_t(y)) << 16) | std::uint16_t(x); }

GteProjection projection(std::uint32_t pc, std::uint32_t input, int tz, std::uint32_t sxy) {
    GteProjection p;
    p.pc = pc;
    p.vxy = input;
    p.vz = 0;
    p.tz = tz;
    p.sxy = sxy;
    return p;
}

}  // namespace

int main() {
    // Frame A projected three inputs; in B the camera moved them 10 right.
    const std::vector<GteProjection> a = {
        projection(0x100, 1, 500, xy(10, 20)), projection(0x100, 2, 500, xy(50, 20)),
        projection(0x100, 3, 500, xy(30, 60))};
    const std::vector<GteProjection> b = {
        projection(0x100, 1, 510, xy(20, 20)), projection(0x100, 2, 510, xy(60, 20)),
        projection(0x100, 3, 510, xy(40, 60))};
    // A flat triangle from those positions, then a sprite nobody projected.
    std::vector<std::uint32_t> stream = {0x20ff0000u, xy(20, 20), xy(60, 20), xy(40, 60),
                                         0x74808080u, xy(100, 100), 0};
    auto blend = prepare_frame_blend(stream, a, b);
    if (blend.primitives != 2 || blend.moved != 1 || blend.moves.size() != 3)
        return fail(1, "one triangle moves, the sprite stays");
    std::vector<std::uint32_t> out;
    apply_frame_blend(blend, 0.0, out);
    if (out[1] != xy(10, 20) || out[2] != xy(50, 20) || out[3] != xy(30, 60) || out[5] != xy(100, 100))
        return fail(2, "t = 0 is A");
    apply_frame_blend(blend, 0.5, out);
    if (out[1] != xy(15, 20) || out[3] != xy(35, 60) || out[0] != stream[0]) return fail(3, "t = 0.5");
    apply_frame_blend(blend, 1.0, out);
    if (out != stream) return fail(4, "t = 1 is B");

    // A vertex B projected but A did not keeps the whole triangle at B.
    auto new_vertex = b;
    new_vertex[2] = projection(0x100, 9, 510, xy(40, 60));
    if (prepare_frame_blend(stream, a, new_vertex).moved != 0) return fail(5, "unmatched vertex");

    // A jump past max_shift is not blended.
    auto far = a;
    far[0].sxy = xy(-200, 20);
    if (prepare_frame_blend(stream, far, b).moved != 0) return fail(6, "far jump");

    // The same input drawn twice: the nearest translation picks the copy.
    auto twice_a = a;
    twice_a.push_back(projection(0x100, 1, 9000, xy(300, 200)));
    auto twice_b = b;
    twice_b.push_back(projection(0x100, 1, 9010, xy(305, 200)));
    blend = prepare_frame_blend(stream, twice_a, twice_b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || out[1] != xy(10, 20)) return fail(7, "nearest translation");

    // Two B projections on one pixel that came from different A points
    // cannot be told apart, so that triangle stays at B.
    auto clash_b = b;
    clash_b.push_back(projection(0x200, 7, 510, xy(20, 20)));
    auto clash_a = a;
    clash_a.push_back(projection(0x200, 7, 500, xy(25, 25)));
    if (prepare_frame_blend(stream, clash_a, clash_b).moved != 0) return fail(8, "ambiguous pixel");

    // Gouraud textured quad and a two-point line find their positions.
    std::vector<std::uint32_t> mixed = {0x3c808080u, xy(20, 20), 0, 0x808080u, xy(60, 20), 0,
                                        0x808080u, xy(40, 60), 0, 0x808080u, xy(20, 20), 0,
                                        0x40ffffffu, xy(60, 20), xy(40, 60)};
    blend = prepare_frame_blend(mixed, a, b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.primitives != 2 || blend.moved != 2 || out[4] != xy(50, 20) || out[10] != xy(10, 20) ||
        out[13] != xy(50, 20) || out[14] != xy(30, 60))
        return fail(9, "quad and line positions");

    // A quad with a corner nobody projected stays at B, but the two corners
    // it shares with the moving triangle follow it, so no crack opens.
    std::vector<std::uint32_t> pair = {0x20ff0000u, xy(20, 20), xy(60, 20), xy(40, 60),
                                       0x28ff0000u, xy(20, 20), xy(60, 20), xy(20, 90), xy(60, 90)};
    blend = prepare_frame_blend(pair, a, b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || blend.shared != 2 || out[5] != out[1] || out[6] != out[2] ||
        out[7] != xy(20, 90) || out[8] != xy(60, 90))
        return fail(10, "shared corners follow the moving neighbour");
    return 0;
}
