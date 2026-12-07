// SPDX-License-Identifier: GPL-3.0-or-later
#include "frame_blend.hpp"

#include <cstdint>
#include <cstdio>
#include <iterator>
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

    // Two B projections on one pixel came from different A points. The
    // triangle takes the place that moves like its other two corners.
    auto clash_b = b;
    clash_b.push_back(projection(0x200, 7, 510, xy(20, 20)));
    auto clash_a = a;
    clash_a.push_back(projection(0x200, 7, 500, xy(25, 25)));
    blend = prepare_frame_blend(stream, clash_a, clash_b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || out[1] != xy(10, 20)) return fail(8, "shared pixel takes the place like its neighbours");

    // No place moves like the others, so the triangle stays at B.
    clash_a[0].sxy = xy(40, 40);
    if (prepare_frame_blend(stream, clash_a, clash_b).moved != 0) return fail(18, "no place fits");

    // Places a pixel apart are one place.
    auto near_a = clash_a;
    near_a[0].sxy = xy(10, 20);
    near_a.back().sxy = xy(11, 21);
    blend = prepare_frame_blend(stream, near_a, clash_b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || out[1] != xy(10, 20)) return fail(19, "near places agree");

    // A drew the point at another code site only.
    auto other_site = a;
    other_site[0].pc = 0x180;
    if (prepare_frame_blend(stream, other_site, b).moved != 1) return fail(20, "same input at another site");

    // Gouraud textured quad and a two-point line find their positions.
    std::vector<std::uint32_t> mixed = {0x3c808080u, xy(20, 20), 0, 0x808080u, xy(60, 20), 0,
                                        0x808080u, xy(40, 60), 0, 0x808080u, xy(20, 20), 0,
                                        0x40ffffffu, xy(60, 20), xy(40, 60)};
    blend = prepare_frame_blend(mixed, a, b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.primitives != 2 || blend.moved != 2 || out[4] != xy(50, 20) || out[10] != xy(10, 20) ||
        out[13] != xy(50, 20) || out[14] != xy(30, 60))
        return fail(9, "quad and line positions");

    // A quad with corners nobody projected does not blend itself. The two
    // corners it shares with the moving triangle follow it, so no crack
    // opens, and the other two take their mean motion, so it does not
    // stretch.
    std::vector<std::uint32_t> pair = {0x20ff0000u, xy(20, 20), xy(60, 20), xy(40, 60),
                                       0x28ff0000u, xy(20, 20), xy(60, 20), xy(20, 90), xy(60, 90)};
    blend = prepare_frame_blend(pair, a, b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || blend.shared != 2 || blend.inferred != 2 || out[5] != out[1] || out[6] != out[2] ||
        out[7] != xy(10, 90) || out[8] != xy(50, 90))
        return fail(10, "shared corners follow the moving neighbour");

    // One shared corner is too little to guess the rest from.
    std::vector<std::uint32_t> one_corner = {0x20ff0000u, xy(20, 20), xy(60, 20), xy(40, 60),
                                             0x20ff0000u, xy(20, 20), xy(20, 90), xy(60, 90)};
    blend = prepare_frame_blend(one_corner, a, b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.shared != 1 || blend.inferred != 0 || out[6] != xy(20, 90)) return fail(15, "one corner infers nothing");

    // Terrain drawn around a local origin: between A and B the origin moved
    // one cell, so every input of B is 1024 less in y than the same point in
    // A. The shift that finds most of them in A matches them all.
    std::vector<GteProjection> grid_a, grid_b;
    for (int i = 0; i < 20; ++i) {
        grid_a.push_back(projection(0x300, xy(i * 64, 1024), 500, xy(i * 10, 100)));
        grid_b.push_back(projection(0x300, xy(i * 64, 0), 510, xy(i * 10 + 4, 100 + i % 3)));
    }
    const std::vector<std::uint32_t> ground = {0x20ff0000u, grid_b[0].sxy, grid_b[1].sxy, grid_b[2].sxy};
    blend = prepare_frame_blend(ground, grid_a, grid_b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || out[1] != xy(0, 100) || out[3] != xy(20, 100)) return fail(16, "origin shift matches");

    // Flat ground: every vertex has one height. After the origin moves,
    // the row that was at input 1024 is at input 0, and its old input 0
    // is still in A as the row in front. The shift must win for every
    // vertex, not only the new row.
    std::vector<GteProjection> flat_a, flat_b;
    for (int i = 0; i < 20; ++i) {
        flat_a.push_back(projection(0x400, xy(i * 64, 0), 500, xy(i * 10, 140)));
        flat_a.push_back(projection(0x400, xy(i * 64, 1024), 500, xy(i * 10, 100)));
        flat_b.push_back(projection(0x400, xy(i * 64, -1024), 510, xy(i * 10 + 4, 141)));
        flat_b.push_back(projection(0x400, xy(i * 64, 0), 510, xy(i * 10 + 4, 101 + i % 3)));
    }
    const std::vector<std::uint32_t> far_row = {0x20ff0000u, flat_b[1].sxy, flat_b[3].sxy, flat_b[5].sxy};
    blend = prepare_frame_blend(far_row, flat_a, flat_b);
    apply_frame_blend(blend, 0.0, out);
    if (blend.moved != 1 || out[1] != xy(0, 100) || out[3] != xy(20, 100)) return fail(21, "flat ground shift");

    // A few misses are new vertices, not a moved origin.
    grid_a.resize(10);
    grid_b.resize(10);
    if (prepare_frame_blend(ground, grid_a, grid_b).moved != 0) return fail(17, "few misses keep no shift");

    // Two 10 by 10 rectangles with a one pixel gap at x = 10. Coverage
    // names the command that drew each pixel and leaves the gap at 0.
    const std::uint32_t whole_area = 0xe4000000u | 1023u | (511u << 10);
    const std::vector<std::uint32_t> gap = {0xe3000000u, whole_area,
                                            0x600000ffu, xy(0, 0), xy(10, 10),
                                            0x60ff0000u, xy(11, 0), xy(10, 10)};
    FillVram picture;
    Gp0Coverage drawn;
    rasterize_gp0_stream(picture, gap, {}, nullptr, &drawn);
    const auto at = [](unsigned x, unsigned y) { return std::size_t(y) * FillVram::width + x; };
    if (drawn.size() != std::size_t(FillVram::width) * FillVram::height || drawn[at(5, 5)] == 0 ||
        drawn[at(15, 5)] == 0 || drawn[at(5, 5)] == drawn[at(15, 5)] || drawn[at(10, 5)] != 0 ||
        drawn[at(25, 5)] != 0)
        return fail(11, "coverage names the command per pixel");

    // B drew the gap, so the blended picture closes it from its neighbours.
    const std::vector<std::uint32_t> solid = {0xe3000000u, whole_area, 0x600000ffu, xy(0, 0), xy(21, 10)};
    FillVram b_picture;
    Gp0Coverage b_drawn;
    rasterize_gp0_stream(b_picture, solid, {}, nullptr, &b_drawn);
    GpuDisplay region;
    region.width = 32;
    region.height = 16;
    FillVram closed_picture = picture;
    if (close_blend_cracks(closed_picture, drawn, b_drawn, region) != 10 ||
        closed_picture.pixel(10, 5) != picture.pixel(9, 5) || closed_picture.pixel(25, 5) != picture.pixel(25, 5))
        return fail(12, "a one pixel crack between two commands closes");

    // A gap B did not draw is a real gap and stays.
    closed_picture = picture;
    if (close_blend_cracks(closed_picture, drawn, drawn, region) != 0) return fail(13, "a gap in B stays open");

    // A hole inside one command (a clear texel) and a run of three stay.
    Gp0Coverage one(drawn.size(), 0), all(drawn.size(), 1);
    one[at(4, 2)] = 7;
    one[at(6, 2)] = 7;
    one[at(4, 4)] = 7;
    one[at(8, 4)] = 8;
    closed_picture = picture;
    if (close_blend_cracks(closed_picture, one, all, region) != 0)
        return fail(14, "holes inside one command and wide runs stay open");

    // A split screen batch sets the bottom area, draws nothing there, then
    // draws the top half. Only the top rows count.
    const auto area_top = [](unsigned y) { return 0xe3000000u | (y << 10); };
    const auto area_bottom = [](unsigned y) { return 0xe4000000u | 511u | (y << 10); };
    const std::uint32_t triangle[] = {0x20ff0000u, xy(0, 0), xy(8, 0), xy(0, 8)};
    std::vector<std::uint32_t> top_half = {area_top(120), area_bottom(239), 0xe5000000u, area_top(0),
                                           area_bottom(119)};
    for (int n = 0; n < 3; ++n) top_half.insert(top_half.end(), std::begin(triangle), std::end(triangle));
    const auto top_rows = batch_draw_rows(top_half);
    if (top_rows.count() != 120 || !top_rows.test(0) || !top_rows.test(119) || top_rows.test(120))
        return fail(15, "a batch counts the rows of its busiest area");

    // The next batch clears and draws the bottom half. Together they cover
    // the buffer.
    std::vector<std::uint32_t> bottom_half = {area_top(120), area_bottom(239), 0x02000000u, xy(0, 120),
                                              xy(512, 120)};
    bottom_half.insert(bottom_half.end(), std::begin(triangle), std::end(triangle));
    const auto bottom_rows = batch_draw_rows(bottom_half);
    if (bottom_rows.count() != 120 || !bottom_rows.test(120) || !bottom_rows.test(239) ||
        (top_rows | bottom_rows).count() != 240)
        return fail(16, "two half batches cover the buffer");

    // A stream that never sets an area counts every row, and one that
    // draws nothing counts none.
    if (batch_draw_rows({triangle, triangle + 4}).count() != 512 ||
        batch_draw_rows({area_top(0), area_bottom(239)}).any())
        return fail(17, "the default area and an empty batch");
    return 0;
}
