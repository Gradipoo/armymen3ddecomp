// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

static int gte_check(void) {
  CPU c;
  memset(&c, 0, sizeof c);
  memset(cop2, 0, sizeof cop2);
  memset(cop2c, 0, sizeof cop2c);
  failures = 0;
  cop_move_n = 0;
  c.r[1] = 4u;
  cop2[1] = 0x000004c0u;
  am3d_cop(&c, cop_mfc2(1, 1));
  am3d_step(&c, 0x44u);
  if (c.r[1] != 4u) return 1;
  am3d_step(&c, 0x48u);
  if (c.r[1] != 0x000004c0u) return 1;
  c.r[1] = 0;
  cop2[1] = 0;
  c.r[4] = 0xa5a5a5a5u;
  am3d_step(&c, 0x20u);
  am3d_cop(&c, cop_mtc2(4, 4));
  am3d_step(&c, 0x24u);
  am3d_cop(&c, cop_mfc2(5, 4));
  cop_gpr_settle(&c);
  uint32_t roundtrip = c.r[5];
  if (roundtrip != 0xa5a5a5a5u || failures != 0) return 1;

  // psx-spx widths: VZ and IR sign-extend a halfword. OTZ and SZ keep an
  // unsigned halfword. SXYP pushes the FIFO and reads SXY2.
  const uint32_t widths[][2] = {
      {1u, 0xffffa5a5u}, {5u, 0xffffa5a5u}, {9u, 0xffffa5a5u},
      {7u, 0x0000a5a5u}, {17u, 0x0000a5a5u}, {19u, 0x0000a5a5u},
  };
  for (const auto &width : widths) {
    c.r[4] = 0xa5a5a5a5u;
    am3d_cop(&c, cop_mtc2(4, (int)width[0]));
    am3d_cop(&c, cop_mfc2(5, (int)width[0]));
    cop_gpr_settle(&c);
    if (c.r[5] != width[1] || cop2[width[0]] != width[1]) return 1;
  }
  store_bytes(0x80120010u, 4, 0x0303205cu, "gte");
  c.r[8] = 0x80120000u;
  am3d_cop(&c, cop_lwc2(8, 18, 0x10));
  if (cop2[18] != 0x205cu) return 1;
  cop2[12] = 1u;
  cop2[13] = 2u;
  cop2[14] = 3u;
  c.r[4] = 4u;
  am3d_cop(&c, cop_mtc2(4, 15));
  am3d_cop(&c, cop_mfc2(5, 15));
  cop_gpr_settle(&c);
  if (cop2[12] != 2u || cop2[13] != 3u || cop2[14] != 4u || c.r[5] != 4u) return 1;
  // IRGB 0x7fff fills IR1-IR3 with 0xf80. ORGB reads them back.
  c.r[4] = 0xffffu;
  am3d_cop(&c, cop_mtc2(4, 28));
  am3d_cop(&c, cop_mfc2(5, 29));
  cop_gpr_settle(&c);
  if (cop2[9] != 0xf80u || cop2[10] != 0xf80u || cop2[11] != 0xf80u || c.r[5] != 0x7fffu) return 1;
  cop2[9] = 0xffffff00u;
  cop2[10] = 0x1000u;
  cop2[11] = 0x0100u;
  am3d_cop(&c, cop_mfc2(5, 28));
  cop_gpr_settle(&c);
  if (c.r[5] != ((2u << 10) | (0x1fu << 5))) return 1;

  c.r[4] = 0u;
  c.r[5] = 10u;
  c.r[6] = 10u << 16;
  am3d_cop(&c, cop_mtc2(4, 12));
  am3d_cop(&c, cop_mtc2(5, 13));
  am3d_cop(&c, cop_mtc2(6, 14));
  cop2[24] = 0x11111111u;
  cop2c[31] = 0x80004000u;
  am3d_step(&c, 0x28u);
  am3d_cop(&c, 0x4b400006u);
  am3d_cop(&c, cop_mfc2(3, 24));
  cop_gpr_settle(&c);
  if (c.r[3] != 100u || cop2c[31] != 0u) return 1;
  cop2[24] = 0u;
  am3d_cop(&c, 0x4a000006u);
  am3d_cop(&c, cop_mfc2(3, 24));
  cop_gpr_settle(&c);
  if (c.r[3] != 100u) return 1;

  store_bytes(0x80120000u, 4, 0u, "gte");
  store_bytes(0x80120004u, 4, 0x000a0000u, "gte");
  store_bytes(0x80120008u, 4, 10u, "gte");
  c.r[8] = 0x80120000u;
  am3d_cop(&c, cop_lwc2(8, 12, 0));
  am3d_cop(&c, cop_lwc2(8, 13, 4));
  am3d_cop(&c, cop_lwc2(8, 14, 8));
  am3d_cop(&c, 0x4b400006u);
  am3d_cop(&c, cop_mfc2(3, 24));
  am3d_cop(&c, cop_swc2(8, 24, 12));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xffffff9cu || read32(0x8012000cu) != 0xffffff9cu || failures != 0) return 1;

  const uint32_t leading_cases[][2] = {
      {0u, 32u}, {0x01000000u, 7u}, {0xffffffffu, 32u},
      {0xffff7fffu, 16u}, {0x80000000u, 1u},
  };
  uint32_t previous_count = 0u;
  for (const auto &test : leading_cases) {
    c.r[4] = test[0];
    am3d_step(&c, 0x60u);
    am3d_cop(&c, cop_mtc2(4, 30));
    am3d_step(&c, 0x64u);
    am3d_cop(&c, cop_mfc2(9, 31));
    am3d_step(&c, 0x68u);
    am3d_cop(&c, cop_mfc2(10, 31));
    am3d_step(&c, 0x6cu);
    am3d_cop(&c, cop_mfc2(11, 31));
    cop_gpr_settle(&c);
    if (c.r[9] != previous_count || c.r[10] != previous_count || c.r[11] != test[1]) return 1;
    previous_count = test[1];
  }
  c.r[8] = 0x80120000u;
  store_bytes(c.r[8], 4, 0x00f00000u, "gte");
  am3d_step(&c, 0x70u);
  am3d_cop(&c, cop_lwc2(8, 30, 0));
  am3d_step(&c, 0x74u);
  am3d_cop(&c, cop_mtc2(0, 31));
  am3d_step(&c, 0x78u);
  am3d_cop(&c, cop_lwc2(8, 31, 0));
  am3d_step(&c, 0x7cu);
  am3d_cop(&c, cop_swc2(8, 31, 12));
  if (read32(0x8012000cu) != 8u || failures != 0) return 1;

  c.r[8] = 0xa5a55a5au;
  am3d_cop(&c, cop_ctc2(8, 0));
  am3d_cop(&c, cop_cfc2(9, 0));
  cop_gpr_settle(&c);
  if (c.r[9] != 0xa5a55a5au || failures != 0) return 1;
  c.r[8] = 0x80000001u;
  am3d_cop(&c, cop_ctc2(8, 5));
  am3d_cop(&c, cop_cfc2(9, 5));
  cop_gpr_settle(&c);
  if (c.r[9] != 0x80000001u) return 1;
  c.r[8] = 0x00018000u;
  am3d_cop(&c, cop_ctc2(8, 26));
  am3d_cop(&c, cop_cfc2(9, 26));
  cop_gpr_settle(&c);
  if (c.r[9] != 0xffff8000u) return 1;

  c.r[8] = 0x00001000u;
  am3d_cop(&c, cop_ctc2(8, 0));
  am3d_cop(&c, cop_ctc2(8, 4));
  c.r[8] = 0;
  am3d_cop(&c, cop_ctc2(8, 1));
  am3d_cop(&c, cop_ctc2(8, 2));
  am3d_cop(&c, cop_ctc2(8, 3));
  am3d_cop(&c, cop_ctc2(8, 5));
  am3d_cop(&c, cop_ctc2(8, 6));
  am3d_cop(&c, cop_ctc2(8, 7));
  am3d_cop(&c, cop_ctc2(8, 27));
  am3d_cop(&c, cop_ctc2(8, 28));
  c.r[8] = 0x00100000u;
  am3d_cop(&c, cop_ctc2(8, 24));
  c.r[8] = 0x00200000u;
  am3d_cop(&c, cop_ctc2(8, 25));
  c.r[8] = 1u;
  am3d_cop(&c, cop_ctc2(8, 26));
  c.r[4] = 1u;
  c.r[5] = 1u;
  am3d_cop(&c, cop_mtc2(4, 0));
  am3d_cop(&c, cop_mtc2(5, 1));
  am3d_step(&c, 0x30u);
  am3d_cop(&c, 0x4a180001u);
  am3d_cop(&c, cop_mfc2(3, 14));
  am3d_cop(&c, cop_mfc2(4, 19));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x00200011u || c.r[4] != 1u || failures != 0) return 1;

  c.r[8] = 0x20001000u;
  am3d_cop(&c, cop_ctc2(8, 0));
  c.r[8] = 0;
  am3d_cop(&c, cop_ctc2(8, 1));
  c.r[8] = 0x00001000u;
  am3d_cop(&c, cop_ctc2(8, 2));
  c.r[8] = 0;
  am3d_cop(&c, cop_ctc2(8, 3));
  c.r[8] = 0x00001000u;
  am3d_cop(&c, cop_ctc2(8, 4));
  c.r[8] = 1u;
  am3d_cop(&c, cop_ctc2(8, 5));
  c.r[8] = 0;
  am3d_cop(&c, cop_ctc2(8, 6));
  am3d_cop(&c, cop_ctc2(8, 7));
  c.r[4] = 0x00030002u;
  c.r[5] = 4u;
  am3d_cop(&c, cop_mtc2(4, 0));
  am3d_cop(&c, cop_mtc2(5, 1));
  am3d_cop(&c, 0x4a080012u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  cop_gpr_settle(&c);
  if (c.r[3] != 9u || c.r[4] != 3u || c.r[5] != 4u || failures != 0) return 1;

  c.r[8] = (uint32_t)-10;
  am3d_cop(&c, cop_ctc2(8, 5));
  am3d_cop(&c, cop_ctc2(8, 6));
  am3d_cop(&c, cop_ctc2(8, 7));
  am3d_cop(&c, 0x4a080012u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  cop_gpr_settle(&c);
  if (c.r[3] != (uint32_t)-2 || c.r[4] != (uint32_t)-7 || c.r[5] != (uint32_t)-6 ||
      failures != 0) return 1;

  c.r[4] = 2u;
  c.r[5] = 3u;
  c.r[6] = 4u;
  am3d_cop(&c, cop_mtc2(4, 9));
  am3d_cop(&c, cop_mtc2(5, 10));
  am3d_cop(&c, cop_mtc2(6, 11));
  am3d_cop(&c, 0x4a41e012u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x00008000u || c.r[4] != 0x00003000u || c.r[5] != 0x00004000u) return 1;
  c.r[8] = 0x0000ffffu;
  am3d_cop(&c, cop_ctc2(8, 0));
  c.r[4] = 1u;
  c.r[5] = 0;
  am3d_cop(&c, cop_mtc2(4, 0));
  am3d_cop(&c, cop_mtc2(5, 1));
  am3d_cop(&c, 0x4a006412u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xffffffffu || c.r[4] != 0u || failures != 0) return 1;

  c.r[8] = 0;
  for (int rd = 8; rd <= 20; rd++) am3d_cop(&c, cop_ctc2(8, rd));
  c.r[4] = 0x10u;
  c.r[5] = 0;
  am3d_cop(&c, cop_mtc2(4, 0));
  am3d_cop(&c, cop_mtc2(5, 1));
  c.r[4] = 0x3a000000u;
  am3d_cop(&c, cop_mtc2(4, 6));
  c.r[4] = 0x11111111u;
  am3d_cop(&c, cop_mtc2(4, 20));
  c.r[4] = 0x22222222u;
  am3d_cop(&c, cop_mtc2(4, 21));
  c.r[4] = 0x33333333u;
  am3d_cop(&c, cop_mtc2(4, 22));
  c.r[8] = 0x00002000u;
  am3d_cop(&c, cop_ctc2(8, 8));
  c.r[8] = 8u;
  am3d_cop(&c, cop_ctc2(8, 13));
  c.r[8] = 0x00000800u;
  am3d_cop(&c, cop_ctc2(8, 16));
  am3d_cop(&c, 0x4ac8041eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_mfc2(5, 22));
  am3d_cop(&c, cop_mfc2(6, 20));
  am3d_cop(&c, cop_mfc2(7, 21));
  am3d_cop(&c, cop_mfc2(8, 26));
  am3d_cop(&c, cop_cfc2(9, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x18u || c.r[4] != 0x18u || c.r[5] != 0x3a000001u ||
      c.r[6] != 0x22222222u || c.r[7] != 0x33333333u || c.r[8] != 0u ||
      c.r[9] != 0u || failures != 0) return 1;

  c.r[8] = 0;
  for (int rd = 8; rd <= 20; rd++) am3d_cop(&c, cop_ctc2(8, rd));
  c.r[4] = 1u;
  c.r[5] = 0;
  am3d_cop(&c, cop_mtc2(4, 0));
  am3d_cop(&c, cop_mtc2(5, 1));
  c.r[8] = 0x0000ffffu;
  am3d_cop(&c, cop_ctc2(8, 8));
  c.r[8] = 0x20u;
  am3d_cop(&c, cop_ctc2(8, 13));
  c.r[8] = 0x00001000u;
  am3d_cop(&c, cop_ctc2(8, 16));
  am3d_cop(&c, 0x4ac8041eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_cfc2(7, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x20u || c.r[4] != 0x20u || c.r[7] != 0x81000000u) return 1;

  c.r[8] = 0;
  for (int rd = 8; rd <= 20; rd++) am3d_cop(&c, cop_ctc2(8, rd));
  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 0));
  c.r[8] = 0x00001000u;
  am3d_cop(&c, cop_ctc2(8, 8));
  c.r[8] = 0x0000ffffu;
  am3d_cop(&c, cop_ctc2(8, 16));
  am3d_cop(&c, 0x4ac8041eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_mfc2(5, 22));
  am3d_cop(&c, cop_cfc2(7, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xffffffffu || c.r[4] != 0u || (c.r[5] & 0xffu) != 0u ||
      c.r[7] != 0x81200000u) return 1;
  am3d_cop(&c, 0x4ac8001eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_cfc2(7, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xffffffffu || c.r[4] != 0xffffffffu || c.r[7] != 0x00200000u) return 1;

  c.r[8] = 0;
  for (int rd = 8; rd <= 20; rd++) am3d_cop(&c, cop_ctc2(8, rd));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 0));
  am3d_cop(&c, cop_mtc2(4, 6));
  c.r[8] = 0x1000u;
  am3d_cop(&c, cop_ctc2(8, 13));
  am3d_cop(&c, 0x4ac8041eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_mfc2(5, 22));
  am3d_cop(&c, cop_cfc2(7, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x1000u || c.r[4] != 0x1000u || c.r[5] != 0x000000ffu ||
      c.r[7] != 0x00200000u) return 1;

  c.r[8] = 0;
  for (int rd = 8; rd <= 20; rd++) am3d_cop(&c, cop_ctc2(8, rd));
  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 0));
  c.r[8] = 0x00001000u;
  am3d_cop(&c, cop_ctc2(8, 8));
  am3d_cop(&c, cop_ctc2(8, 16));
  am3d_cop(&c, 0x4ac0041eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x01000000u || c.r[4] != 0x7fffu || failures != 0) return 1;

  c.r[4] = 0x1000u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 0x20u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0x10u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 0x08u;
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[4] = 0x3a000000u;
  am3d_cop(&c, cop_mtc2(4, 6));
  c.r[4] = 0x11111111u;
  am3d_cop(&c, cop_mtc2(4, 20));
  c.r[4] = 0x22222222u;
  am3d_cop(&c, cop_mtc2(4, 21));
  c.r[4] = 0x33333333u;
  am3d_cop(&c, cop_mtc2(4, 22));
  am3d_cop(&c, 0x4b98003du);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  am3d_cop(&c, cop_mfc2(6, 9));
  am3d_cop(&c, cop_mfc2(7, 22));
  am3d_cop(&c, cop_mfc2(8, 20));
  am3d_cop(&c, cop_mfc2(9, 21));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x20u || c.r[4] != 0x10u || c.r[5] != 0x08u || c.r[6] != 0x20u ||
      c.r[7] != 0x3a000102u || c.r[8] != 0x22222222u || c.r[9] != 0x33333333u ||
      failures != 0) return 1;
  am3d_cop(&c, 0x4b90003du);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_mfc2(5, 22));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x00020000u || c.r[4] != 0x7fffu || c.r[5] != 0x3affffffu) return 1;

  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 0xffffffffu;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4b90043du);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xffffffffu || c.r[4] != 0u) return 1;
  c.r[4] = 0xffffffffu;
  am3d_cop(&c, cop_mtc2(4, 9));
  am3d_cop(&c, 0x4b90003du);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xffffffffu || c.r[4] != 0xffffffffu) return 1;

  c.r[4] = 0x1000u;
  am3d_cop(&c, cop_mtc2(4, 8));
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, cop_mtc2(4, 6));
  am3d_cop(&c, 0x4b98003du);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_mfc2(5, 22));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x1000u || c.r[4] != 0x1000u || c.r[5] != 0x000000ffu || failures != 0) return 1;

  c.r[4] = 0x10u;
  am3d_cop(&c, cop_mtc2(4, 25));
  c.r[4] = 0x08u;
  am3d_cop(&c, cop_mtc2(4, 26));
  c.r[4] = 0x04u;
  am3d_cop(&c, cop_mtc2(4, 27));
  c.r[4] = 0x1000u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 0x20u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0x10u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 0x08u;
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[4] = 0x3a000000u;
  am3d_cop(&c, cop_mtc2(4, 6));
  c.r[4] = 0x11111111u;
  am3d_cop(&c, cop_mtc2(4, 20));
  c.r[4] = 0x22222222u;
  am3d_cop(&c, cop_mtc2(4, 21));
  c.r[4] = 0x33333333u;
  am3d_cop(&c, cop_mtc2(4, 22));
  am3d_cop(&c, 0x4ba8003eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  am3d_cop(&c, cop_mfc2(6, 9));
  am3d_cop(&c, cop_mfc2(7, 22));
  am3d_cop(&c, cop_mfc2(8, 20));
  am3d_cop(&c, cop_mfc2(9, 21));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x30u || c.r[4] != 0x18u || c.r[5] != 0x0cu || c.r[6] != 0x30u ||
      c.r[7] != 0x3a000103u || c.r[8] != 0x22222222u || c.r[9] != 0x33333333u ||
      failures != 0) return 1;

  c.r[4] = 0x10u;
  am3d_cop(&c, cop_mtc2(4, 25));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 26));
  am3d_cop(&c, cop_mtc2(4, 27));
  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 2u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4ba0003eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x12u || failures != 0) return 1;
  c.r[4] = 0x10u;
  am3d_cop(&c, cop_mtc2(4, 25));
  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 2u;
  am3d_cop(&c, cop_mtc2(4, 9));
  am3d_cop(&c, 0x4ba8003eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x10u || failures != 0) return 1;

  c.r[4] = 0x7fffu;
  am3d_cop(&c, cop_mtc2(4, 25));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 26));
  am3d_cop(&c, cop_mtc2(4, 27));
  c.r[4] = 0x1000u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4ba8003eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x8000u || c.r[4] != 0x7fffu || failures != 0) return 1;

  c.r[4] = 0xffffffffu;
  am3d_cop(&c, cop_mtc2(4, 25));
  c.r[4] = 1u;
  am3d_cop(&c, cop_mtc2(4, 8));
  c.r[4] = 0xffffffffu;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4ba0043eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xfffffffeu || c.r[4] != 0u) return 1;
  c.r[4] = 0xffffffffu;
  am3d_cop(&c, cop_mtc2(4, 25));
  c.r[4] = 0xffffffffu;
  am3d_cop(&c, cop_mtc2(4, 9));
  am3d_cop(&c, 0x4ba0003eu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xfffffffeu || c.r[4] != 0xfffffffeu) return 1;

  c.r[4] = 2u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 3u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 4u;
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[8] = 5u;
  am3d_cop(&c, cop_ctc2(8, 0));
  c.r[8] = 6u;
  am3d_cop(&c, cop_ctc2(8, 2));
  c.r[8] = 7u;
  am3d_cop(&c, cop_ctc2(8, 4));
  c.r[4] = 0x11111111u;
  am3d_cop(&c, cop_mtc2(4, 22));
  am3d_cop(&c, 0x4b70000cu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  am3d_cop(&c, cop_mfc2(6, 10));
  am3d_cop(&c, cop_mfc2(7, 22));
  am3d_cop(&c, cop_cfc2(8, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 3u || c.r[4] != 0xfffffffa || c.r[5] != 3u || c.r[6] != 0xfffffffa ||
      c.r[7] != 0x11111111u || c.r[8] != 0u || failures != 0) return 1;

  c.r[4] = 0x1000u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0x2000u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 0x3000u;
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[8] = 0x4000u;
  am3d_cop(&c, cop_ctc2(8, 0));
  c.r[8] = 0x5000u;
  am3d_cop(&c, cop_ctc2(8, 2));
  c.r[8] = 0x6000u;
  am3d_cop(&c, cop_ctc2(8, 4));
  am3d_cop(&c, 0x4b78000cu);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  am3d_cop(&c, cop_mfc2(6, 10));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x3000u || c.r[4] != 0xffffa000u || c.r[5] != 0x3000u ||
      c.r[6] != 0xffffa000u || failures != 0) return 1;

  c.r[4] = 0x7fffu;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[8] = 0;
  am3d_cop(&c, cop_ctc2(8, 0));
  am3d_cop(&c, cop_ctc2(8, 2));
  c.r[8] = 0x1001u;
  am3d_cop(&c, cop_ctc2(8, 4));
  am3d_cop(&c, 0x4b78000cu);
  am3d_cop(&c, cop_mfc2(3, 26));
  am3d_cop(&c, cop_mfc2(4, 10));
  am3d_cop(&c, cop_cfc2(5, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x8006u || c.r[4] != 0x7fffu || c.r[5] != 0x80800000u || failures != 0) return 1;

  c.r[4] = 2u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 3u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 4u;
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[8] = 5u;
  am3d_cop(&c, cop_ctc2(8, 0));
  c.r[8] = 6u;
  am3d_cop(&c, cop_ctc2(8, 2));
  c.r[8] = 7u;
  am3d_cop(&c, cop_ctc2(8, 4));
  am3d_cop(&c, 0x4b70040cu);
  am3d_cop(&c, cop_mfc2(3, 26));
  am3d_cop(&c, cop_mfc2(4, 10));
  cop_gpr_settle(&c);
  if (c.r[3] != 0xfffffffa || c.r[4] != 0u || failures != 0) return 1;

  c.r[4] = 2u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 3u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 4u;
  am3d_cop(&c, cop_mtc2(4, 11));
  c.r[4] = 0x11111111u;
  am3d_cop(&c, cop_mtc2(4, 22));
  am3d_cop(&c, 0x4aa00428u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  am3d_cop(&c, cop_mfc2(6, 9));
  am3d_cop(&c, cop_mfc2(7, 22));
  am3d_cop(&c, cop_cfc2(8, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 4u || c.r[4] != 9u || c.r[5] != 16u || c.r[6] != 4u ||
      c.r[7] != 0x11111111u || c.r[8] != 0u || failures != 0) return 1;

  c.r[4] = 0x1000u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0x800u;
  am3d_cop(&c, cop_mtc2(4, 10));
  c.r[4] = 0x400u;
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4aa80428u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 26));
  am3d_cop(&c, cop_mfc2(5, 27));
  am3d_cop(&c, cop_mfc2(6, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x1000u || c.r[4] != 0x400u || c.r[5] != 0x100u ||
      c.r[6] != 0x1000u || failures != 0) return 1;

  c.r[4] = 0x100u;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4aa00428u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  am3d_cop(&c, cop_cfc2(5, 31));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x10000u || c.r[4] != 0x7fffu || c.r[5] != 0x81000000u || failures != 0) return 1;
  c.r[4] = 0x100u;
  am3d_cop(&c, cop_mtc2(4, 9));
  am3d_cop(&c, 0x4aa00028u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 0x10000u || c.r[4] != 0x7fffu || failures != 0) return 1;

  c.r[4] = 0xfffffffeu;
  am3d_cop(&c, cop_mtc2(4, 9));
  c.r[4] = 0;
  am3d_cop(&c, cop_mtc2(4, 10));
  am3d_cop(&c, cop_mtc2(4, 11));
  am3d_cop(&c, 0x4aa00428u);
  am3d_cop(&c, cop_mfc2(3, 25));
  am3d_cop(&c, cop_mfc2(4, 9));
  cop_gpr_settle(&c);
  if (c.r[3] != 4u || c.r[4] != 4u || failures != 0) return 1;

  uint32_t epc = am3d_mfc0(&c, 14);
  if (epc != 0u || failures != 0) return 1;

  printf("gte mfc2=0x%08x nclip=100 swc2=0xffffff9c rtps_sxy2=0x00200011 rtps_sz3=0x00000001 mvmva_mac1=0x00000009 ncs_mac1=0x00000018 ncs_ir1=0x00000018 ncs_rgb2=0x3a000001 ncs_clamp_mac=0xffffffff ncs_clamp_ir=0x00000000 ncs_open_ir=0xffffffff ncs_sat_rgb=0x000000ff ncs_sf0_mac=0x01000000 gpf_mac1=0x00000020 gpf_ir1=0x00000020 gpf_rgb2=0x3a000102 gpf_sf0_mac=0x00020000 gpf_clamp_ir=0x00007fff gpf_neg_ir=0x00000000 gpf_open_ir=0xffffffff gpf_sat_rgb=0x000000ff gpl_mac1=0x00000030 gpl_ir1=0x00000030 gpl_rgb2=0x3a000103 gpl_sf0_mac=0x00000012 gpl_clamp_mac=0x00008000 gpl_clamp_ir=0x00007fff gpl_neg_mac=0xfffffffe gpl_neg_ir=0x00000000 gpl_open_ir=0xfffffffe op_sf0_mac1=0x00000003 op_sf0_mac2=0xfffffffa op_sf0_mac3=0x00000003 op_sf0_ir2=0xfffffffa op_mac1=0x00003000 op_mac2=0xffffa000 op_mac3=0x00003000 op_clamp_mac=0x00008006 op_clamp_ir=0x00007fff op_lm_mac=0xfffffffa op_lm_ir=0x00000000 sqr_sf0_mac1=0x00000004 sqr_sf0_mac2=0x00000009 sqr_sf0_mac3=0x00000010 sqr_sf0_ir1=0x00000004 sqr_sf1_mac1=0x00001000 sqr_sf1_mac2=0x00000400 sqr_sf1_mac3=0x00000100 sqr_clamp_mac=0x00010000 sqr_clamp_ir=0x00007fff sqr_neg_mac=0x00000004 sqr_neg_ir=0x00000004 epc=0x%08x\n",
         roundtrip, epc);

  memset(cop2, 0, sizeof cop2);
  memset(cop2c, 0, sizeof cop2c);
  cop2[0] = 0x00020001u;
  cop2[2] = 0xfffc0008u;
  cop2[3] = 512u;
  cop2[4] = 0x0006000cu;
  cop2[5] = 1024u;
  cop2[19] = 77u;
  cop2c[0] = cop2c[2] = cop2c[4] = 4096u;
  cop2c[26] = cop2c[27] = 256u;
  cop2c[31] = 0xffffffffu;
  am3d_cop(&c, 0x4a280030u);
  if (cop2[12] != 0x00030001u || cop2[13] != 0xfffe0004u ||
      cop2[14] != 0x00010003u || cop2[15] != cop2[14] ||
      cop2[16] != 77u || cop2[17] != 0u || cop2[18] != 512u || cop2[19] != 1024u ||
      cop2[24] != 0x00400000u || cop2[8] != 1024u ||
      cop2[25] != 12u || cop2[26] != 6u || cop2[27] != 1024u ||
      cop2c[31] != 0x80020000u || failures != 0) return 1;
  am3d_cop(&c, 0x4a200030u);
  if (cop2[11] != 32767u || (cop2c[31] & 0x00400000u) != 0u || failures != 0) return 1;
  printf("rtpt pass\n");
  return 0;
}
