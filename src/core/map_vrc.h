#pragma once

#include "map_internal.h"

typedef struct
{
  uint prescaler;
  uint latch;
  uint counter;
  u8 ctrl;
  u8 vrc3;
} map_vrc_irq;

static void map_vrc_irq_ctrl(u8 val)
{
  map_vrc_irq* reg = (map_vrc_irq*)map_reg();
  reg->ctrl = val;
  if (val & 0x02) {
    reg->counter = reg->latch;
  }
  map_irq(false);
  reg->prescaler = 0;
}

static void map_vrc_irq_ack()
{
  map_vrc_irq* reg = (map_vrc_irq*)map_reg();
  reg->ctrl = (reg->ctrl & 0x05) | ((reg->ctrl & 0x01) << 1);
  map_irq(false);
}

static void map_vrc_cpu_cyc()
{
  map_vrc_irq* reg = (map_vrc_irq*)map_reg();
  if (reg->ctrl & 0x02) {
    bool clock = false;
    if (reg->vrc3 || (reg->ctrl & 0x04)) {
      clock = true;
    } else {
      reg->prescaler += 3;
      if (reg->prescaler >= 341) {
        reg->prescaler -= 341;
        clock = true;
      }
    }
    if (clock) {
      uint mask = (reg->vrc3 && (reg->ctrl & 0x04) == 0) ? 0xFFFF : 0xFF;
      if ((reg->counter & mask) == (0xFFFF & mask)) {
        reg->counter = (reg->latch & mask);
        map_irq(true); // todo: probably should trig later
      } else {
        ++reg->counter;
      }
    }
  }
}

typedef struct
{
  map_vrc_irq irq;
  u8 is_vrc4;
  u8 is_vrc2a;
  u8 a0_mask;
  u8 a1_mask;
  u8 prg_ctrl;
  u8 microwire_latch;
  u8 prg0;
  u8 prg1;
  u8 mirror;
  uint chr[8];
} map_vrc2_vrc4;
static_assert(sizeof(map_vrc2_vrc4) <= MAP_REG_SIZE);

static void map_vrc2_vrc4_update()
{
  map_vrc2_vrc4* reg = (map_vrc2_vrc4*)map_reg();
  if (reg->is_vrc4) {
    if (reg->prg_ctrl & 0x01) {
      map_prg_ram_page_8k(0, 3, false);
    } else {
      map_prg_clear_page_8k(3);
    }
    if (reg->prg_ctrl & 0x02) {
      map_prg_rom_page_8k(-2, 4);
      map_prg_rom_page_8k(reg->prg1, 5);
      map_prg_rom_page_8k(reg->prg0, 6);
    } else {
      map_prg_rom_page_8k(reg->prg0, 4);
      map_prg_rom_page_8k(reg->prg1, 5);
      map_prg_rom_page_8k(-2, 6);
    }
  } else {
    map_prg_rom_page_8k(reg->prg0, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
  }
  for (uint i = 0; i < 8; ++i) {
    map_chr_page_1k(reg->chr[i], i);
  }
  switch (reg->mirror) {
    case 0: map_ciram_vert_mirror(); break;
    case 1: map_ciram_horiz_mirror(); break;
    case 2: map_ciram_single_low(); break;
    case 3: map_ciram_single_high(); break;
  }
}

static bool map_vrc2_vrc4_cpu_write(uint addr, uint val)
{
  map_vrc2_vrc4* reg = (map_vrc2_vrc4*)map_reg();
  if (!reg->is_vrc4 && addr >= 0x6000 && addr <= 0x6FFF) {
    reg->microwire_latch = (val & 1);
    return true;
  }
  if (addr < 0x8000) {
    return false;
  }
  uint a0 = (addr & reg->a0_mask) ? 1 : 0;
  uint a1 = (addr & reg->a1_mask) ? 2 : 0;
  addr = (addr & 0xF000) | a1 | a0;
  switch (addr) {
    case 0x8000:
    case 0x8001:
    case 0x8002:
    case 0x8003:
      reg->prg0 = (val & 0x1F);
      map_vrc2_vrc4_update();
      break;
    case 0xA000:
    case 0xA001:
    case 0xA002:
    case 0xA003:
      reg->prg1 = (val & 0x1F);
      map_vrc2_vrc4_update();
      break;
    case 0x9002:
      if (reg->is_vrc4) {
        reg->prg_ctrl = val;
        map_vrc2_vrc4_update();
        break;
      }
    case 0x9001:
    case 0x9003:
      if (reg->is_vrc4) {
        break;
      }
    case 0x9000:
      reg->mirror = (val & (reg->is_vrc4 ? 0x03 : 0x01));
      map_vrc2_vrc4_update();
      break;
    case 0xB000:
    case 0xB002:
    case 0xC000:
    case 0xC002:
    case 0xD000:
    case 0xD002:
    case 0xE000:
    case 0xE002: {
      uint idx = (((addr - 0xB000) & 0x3000) >> 11) | ((addr & 0x02) >> 1);
      if (reg->is_vrc2a) {
        val >>= 1;
      }
      reg->chr[idx] = (reg->chr[idx] & 0xFFF0) | (val & 0x0F);
      map_vrc2_vrc4_update();
      break;
    }
    case 0xB001:
    case 0xB003:
    case 0xC001:
    case 0xC003:
    case 0xD001:
    case 0xD003:
    case 0xE001:
    case 0xE003: {
      uint idx = (((addr - 0xB000) & 0x3000) >> 11) | ((addr & 0x02) >> 1);
      if (reg->is_vrc2a) {
        val >>= 1;
      }
      reg->chr[idx] = (reg->chr[idx] & 0x000F) | ((val & (reg->is_vrc4 ? 0x1F : 0x0F)) << 4);
      map_vrc2_vrc4_update();
      break;
    }
    case 0xF000: reg->irq.latch = (reg->irq.latch & 0xF0) | (val & 0x0F); break;
    case 0xF001: reg->irq.latch = (reg->irq.latch & 0x0F) | ((val & 0x0F) << 4); break;
    case 0xF002: map_vrc_irq_ctrl(val); break;
    case 0xF003: map_vrc_irq_ack(); break;
  }
  return true;
}

static bool map_vrc2_cpu_read(uint addr, uint* val, bool)
{
  if (addr >= 0x6000 && addr <= 0x6FFF) {
    map_vrc2_vrc4* reg = (map_vrc2_vrc4*)map_reg();
    *val = ((*val) & 0xFE) | reg->microwire_latch;
    return true;
  }
  return false;
}

void map_vrc2_vrc4_load()
{
  mn_rom rom = mn_rom_get();
  map_vrc2_vrc4* reg = (map_vrc2_vrc4*)map_reg();
  reg->is_vrc4 = (rom->submapper < 3);
  uint a0_lo = 0;
  uint a1_lo = 0;
  uint a0_hi = 0;
  uint a1_hi = 0;
  switch (rom->mapper) {
    case 21:
      a0_lo = 0x02;
      a1_lo = 0x04;
      a0_hi = 0x40;
      a1_hi = 0x80;
      break;
    case 22:
      reg->is_vrc4 = false;
      reg->is_vrc2a = true;
      a0_lo = 0x02;
      a1_lo = 0x01;
      break;
    case 23:
      a0_lo = 0x01;
      a1_lo = 0x02;
      a0_hi = 0x04;
      a1_hi = 0x08;
      break;
    case 25:
      a0_lo = 0x02;
      a1_lo = 0x01;
      a0_hi = 0x08;
      a1_hi = 0x04;
      break;
    case 27: // clone VRC4f 23-1
      a0_lo = 0x01;
      a1_lo = 0x02;
      break;
  }
  if (rom->submapper) {
    if (rom->submapper & 1) {
      a0_hi = 0;
      a1_hi = 0;
    } else {
      a0_lo = 0;
      a1_lo = 0;
    }
  }
  reg->a0_mask = (a0_hi | a0_lo);
  reg->a1_mask = (a1_hi | a1_lo);
  if (reg->is_vrc4) {
    map_set_cpu_cyc_cb(map_vrc_cpu_cyc);
  } else {
    map_set_cpu_read_cb(map_vrc2_cpu_read);
  }
  map_set_cpu_write_cb(map_vrc2_vrc4_cpu_write);
  map_vrc2_vrc4_update();
}

typedef struct
{
  map_vrc_irq irq;
  u8 a0_mask;
  u8 a1_mask;
  u8 ctrl;
  u8 prg0;
  u8 prg1;
  uint chr[8];
} map_vrc6;
static_assert(sizeof(map_vrc6) <= MAP_REG_SIZE);

static void map_vrc6_update()
{
  map_vrc6* reg = (map_vrc6*)map_reg();
  if (reg->ctrl & 0x80) {
    map_prg_ram_page_8k(0, 3, false);
  } else {
    map_prg_clear_page_8k(3);
  }

  map_prg_rom_page_16k(reg->prg0, 2);
  map_prg_rom_page_8k(reg->prg1, 6);

  switch (reg->ctrl & 3) {
    case 0:
      map_chr_page_1k(reg->chr[0], 0);
      map_chr_page_1k(reg->chr[1], 1);
      map_chr_page_1k(reg->chr[2], 2);
      map_chr_page_1k(reg->chr[3], 3);
      map_chr_page_1k(reg->chr[4], 4);
      map_chr_page_1k(reg->chr[5], 5);
      map_chr_page_1k(reg->chr[6], 6);
      map_chr_page_1k(reg->chr[7], 7);
      break;
    case 1:
      if (reg->ctrl & 0x20) {
        map_chr_page_2k(reg->chr[0] >> 1, 0);
        map_chr_page_2k(reg->chr[1] >> 1, 1);
        map_chr_page_2k(reg->chr[2] >> 1, 2);
        map_chr_page_2k(reg->chr[3] >> 1, 3);
      } else {
        map_chr_page_1k(reg->chr[0], 0);
        map_chr_page_1k(reg->chr[0], 1);
        map_chr_page_1k(reg->chr[1], 2);
        map_chr_page_1k(reg->chr[1], 3);
        map_chr_page_1k(reg->chr[2], 4);
        map_chr_page_1k(reg->chr[2], 5);
        map_chr_page_1k(reg->chr[3], 6);
        map_chr_page_1k(reg->chr[3], 7);
      }
      break;
    case 2:
    case 3:
      map_chr_page_1k(reg->chr[0], 0);
      map_chr_page_1k(reg->chr[1], 1);
      map_chr_page_1k(reg->chr[2], 2);
      map_chr_page_1k(reg->chr[3], 3);
      if (reg->ctrl & 0x20) {
        map_chr_page_2k(reg->chr[4] >> 1, 2);
        map_chr_page_2k(reg->chr[5] >> 1, 3);
      } else {
        map_chr_page_1k(reg->chr[4], 4);
        map_chr_page_1k(reg->chr[4], 5);
        map_chr_page_1k(reg->chr[5], 6);
        map_chr_page_1k(reg->chr[5], 7);
      }
      break;
  }

  uint nt4 = reg->chr[4];
  uint nt5 = reg->chr[5];
  uint nt6 = reg->chr[6];
  uint nt7 = reg->chr[7];
  uint nt60 = (nt6 & 0xFE) | 0;
  uint nt61 = (nt6 & 0xFE) | 1;
  uint nt70 = (nt7 & 0xFE) | 0;
  uint nt71 = (nt7 & 0xFE) | 1;
  bool use_chr = (reg->ctrl & 0x10);
  if (!use_chr) {
    nt4 &= 1;
    nt5 &= 1;
    nt6 &= 1;
    nt7 &= 1;
    nt60 &= 1;
    nt61 &= 1;
    nt70 &= 1;
    nt71 &= 1;
  }

  switch (reg->ctrl & 0x2F) {
    case 0x20:
    case 0x27:
      map_nt_page(nt60, 0x8, use_chr);
      map_nt_page(nt61, 0x9, use_chr);
      map_nt_page(nt70, 0xA, use_chr);
      map_nt_page(nt71, 0xB, use_chr);
      break;
    case 0x23:
    case 0x24:
      map_nt_page(nt60, 0x8, use_chr);
      map_nt_page(nt70, 0x9, use_chr);
      map_nt_page(nt61, 0xA, use_chr);
      map_nt_page(nt71, 0xB, use_chr);
      break;
    case 0x28:
    case 0x2F:
      map_nt_page(nt60, 0x8, use_chr);
      map_nt_page(nt60, 0x9, use_chr);
      map_nt_page(nt70, 0xA, use_chr);
      map_nt_page(nt70, 0xB, use_chr);
      break;
    case 0x2B:
    case 0x2C:
      map_nt_page(nt61, 0x8, use_chr);
      map_nt_page(nt71, 0x9, use_chr);
      map_nt_page(nt61, 0xA, use_chr);
      map_nt_page(nt71, 0xB, use_chr);
      break;
    default:
      switch (reg->ctrl & 7) {
        case 0:
        case 6:
        case 7:
          map_nt_page(nt6, 0x8, use_chr);
          map_nt_page(nt6, 0x9, use_chr);
          map_nt_page(nt7, 0xA, use_chr);
          map_nt_page(nt7, 0xB, use_chr);
          break;
        case 1:
        case 5:
          map_nt_page(nt4, 0x8, use_chr);
          map_nt_page(nt5, 0x9, use_chr);
          map_nt_page(nt6, 0xA, use_chr);
          map_nt_page(nt7, 0xB, use_chr);
          break;
        case 2:
        case 3:
        case 4:
          map_nt_page(nt6, 0x8, use_chr);
          map_nt_page(nt7, 0x9, use_chr);
          map_nt_page(nt6, 0xA, use_chr);
          map_nt_page(nt7, 0xB, use_chr);
          break;
      }
  }
}

static bool map_vrc6_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_vrc6* reg = (map_vrc6*)map_reg();
  uint a0 = (addr & reg->a0_mask) ? 1 : 0;
  uint a1 = (addr & reg->a1_mask) ? 2 : 0;
  addr = (addr & 0xF000) | a1 | a0;
  switch (addr) {
    case 0x8000:
    case 0x8001:
    case 0x8002:
    case 0x8003:
      reg->prg0 = (val & 0x0F);
      map_vrc6_update();
      break;
    case 0x9000:
    case 0x9001:
    case 0x9002:
    case 0x9003:
    case 0xA000:
    case 0xA001:
    case 0xA002:
    case 0xA003:
    case 0xB000:
    case 0xB001:
    case 0xB002:
      // todo: audio
      break;
    case 0xB003:
      reg->ctrl = val;
      map_vrc6_update();
      break;
    case 0xC000:
    case 0xC001:
    case 0xC002:
    case 0xC003:
      reg->prg1 = (val & 0x1F);
      map_vrc6_update();
      break;
    case 0xD000:
    case 0xD001:
    case 0xD002:
    case 0xD003:
    case 0xE000:
    case 0xE001:
    case 0xE002:
    case 0xE003:
      reg->chr[((addr & 0x2000) >> 11) | (addr & 3)] = val;
      map_vrc6_update();
      break;
    case 0xF000: reg->irq.latch = val; break;
    case 0xF001: map_vrc_irq_ctrl(val); break;
    case 0xF002: map_vrc_irq_ack(); break;
  }
  return true;
}

void map_vrc6_load()
{
  map_set_cpu_cyc_cb(map_vrc_cpu_cyc);
  map_set_cpu_write_cb(map_vrc6_cpu_write);
  map_vrc6_update();
}

void map_vrc6a_load()
{
  map_vrc6* reg = (map_vrc6*)map_reg();
  reg->a0_mask = 1;
  reg->a1_mask = 2;
  map_vrc6_load();
}

void map_vrc6b_load()
{
  map_vrc6* reg = (map_vrc6*)map_reg();
  reg->a0_mask = 2;
  reg->a1_mask = 1;
  map_vrc6_load();
}

typedef struct
{
  map_vrc_irq irq;
  u8 prg;
} map_vrc3;
static_assert(sizeof(map_vrc3) <= MAP_REG_SIZE);

static void map_vrc3_update()
{
  map_vrc3* reg = (map_vrc3*)map_reg();
  map_prg_rom_page_16k(reg->prg, 2);
}

static bool map_vrc3_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_vrc3* reg = (map_vrc3*)map_reg();
  switch (addr & 0xF000) {
    case 0xF000:
      reg->prg = (val & 7);
      map_vrc3_update();
      break;
    case 0x8000: reg->irq.latch = (reg->irq.latch & 0xFFF0) | (val & 0x0F); break;
    case 0x9000: reg->irq.latch = (reg->irq.latch & 0xFF0F) | ((val & 0x0F) << 4); break;
    case 0xA000: reg->irq.latch = (reg->irq.latch & 0xF0FF) | ((val & 0x0F) << 8); break;
    case 0xB000: reg->irq.latch = (reg->irq.latch & 0x0FFF) | ((val & 0x0F) << 12); break;
    case 0xC000: map_vrc_irq_ctrl(val); break;
    case 0xD000: map_vrc_irq_ack(); break;
  }
  return true;
}

void map_vrc3_load()
{
  map_vrc_irq* reg = (map_vrc_irq*)map_reg();
  reg->vrc3 = true;
  map_set_cpu_cyc_cb(map_vrc_cpu_cyc);
  map_set_cpu_write_cb(map_vrc3_cpu_write);
  map_vrc3_update();
}

typedef struct
{
  u8 prg0;
  u8 prg1;
  u8 prg2;
  u8 chr0;
  u8 chr1;
  u8 mirror;
} map_vrc1;
static_assert(sizeof(map_vrc1) <= MAP_REG_SIZE);

static void map_vrc1_update()
{
  map_vrc1* reg = (map_vrc1*)map_reg();
  mn_rom rom = mn_rom_get();
  map_prg_rom_page_8k(reg->prg0, 4);
  map_prg_rom_page_8k(reg->prg1, 5);
  map_prg_rom_page_8k(reg->prg2, 6);
  map_chr_page_4k(reg->chr0, 0);
  map_chr_page_4k(reg->chr1, 1);
  if (!rom->alt_mirror) {
    if (reg->mirror) {
      map_ciram_horiz_mirror();
    } else {
      map_ciram_vert_mirror();
    }
  }
}

static bool map_vrc1_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_vrc1* reg = (map_vrc1*)map_reg();
  switch (addr & 0xF000) {
    case 0x8000:
      reg->prg0 = (val & 0x0F);
      map_vrc1_update();
      break;
    case 0xA000:
      reg->prg1 = (val & 0x0F);
      map_vrc1_update();
      break;
    case 0xC000:
      reg->prg2 = (val & 0x0F);
      map_vrc1_update();
      break;
    case 0x9000:
      reg->mirror = (val & 1);
      reg->chr0 = (reg->chr0 & 0x0F) | ((val & 0x02) << 3);
      reg->chr1 = (reg->chr1 & 0x0F) | ((val & 0x04) << 2);
      map_vrc1_update();
      break;
    case 0xE000:
      reg->chr0 = (reg->chr0 & 0x10) | (val & 0x0F);
      map_vrc1_update();
      break;
    case 0xF000:
      reg->chr1 = (reg->chr1 & 0x10) | (val & 0x0F);
      map_vrc1_update();
      break;
  }
  return true;
}

void map_vrc1_load()
{
  map_set_cpu_write_cb(map_vrc1_cpu_write);
  map_vrc1_update();
}

typedef struct
{
  map_vrc_irq irq;
  u8 a43_mask;
  u8 prg0;
  u8 prg1;
  u8 prg2;
  u8 prg_ram;
  u8 mirror;
  u8 chr[8];
} map_vrc7;
static_assert(sizeof(map_vrc7) <= MAP_REG_SIZE);

static void map_vrc7_update()
{
  map_vrc7* reg = (map_vrc7*)map_reg();
  map_prg_rom_page_8k(reg->prg0, 4);
  map_prg_rom_page_8k(reg->prg1, 5);
  map_prg_rom_page_8k(reg->prg2, 6);
  if (reg->prg_ram) {
    map_prg_ram_page_8k(0, 3, false);
  } else {
    map_prg_clear_page_8k(3);
  }
  for (uint i = 0; i < 8; ++i) {
    map_chr_page_1k(reg->chr[i], i);
  }
  switch (reg->mirror) {
    case 0: map_ciram_vert_mirror(); break;
    case 1: map_ciram_horiz_mirror(); break;
    case 2: map_ciram_single_low(); break;
    case 3: map_ciram_single_high(); break;
  }
}

static bool map_vrc7_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_vrc7* reg = (map_vrc7*)map_reg();
  switch (addr & 0xF018) {
    case 0x8000:
      reg->prg0 = (val & 0x3F);
      map_vrc7_update();
      break;
    case 0x8008:
    case 0x8010:
      if (addr & reg->a43_mask) {
        reg->prg1 = (val & 0x3F);
        map_vrc7_update();
      }
      break;
    case 0x9000:
      reg->prg2 = (val & 0x3F);
      map_vrc7_update();
      break;
    case 0xA000:
    case 0xA008:
    case 0xA010:
    case 0xB000:
    case 0xB008:
    case 0xB010:
    case 0xC000:
    case 0xC008:
    case 0xC010:
    case 0xD000:
    case 0xD008:
    case 0xD010: {
      uint idx = (((addr - 0xA000) & 0x3000) >> 11) | ((addr & reg->a43_mask) ? 1 : 0);
      reg->chr[idx] = val;
      map_vrc7_update();
      break;
    }
    case 0xE000:
      if (val & 0x40) {
        // todo: silence expansion sound if set
      }
      reg->mirror = (val & 3);
      reg->prg_ram = (val & 0x80);
      map_vrc7_update();
      break;
    case 0xE008:
    case 0xE010:
      if (addr & reg->a43_mask) {
        reg->irq.latch = val;
      }
      break;
    case 0xF000: map_vrc_irq_ctrl(val); break;
    case 0xF008:
    case 0xF010:
      if (addr & reg->a43_mask) {
        map_vrc_irq_ack();
      }
      break;
    case 0x9010:
    case 0x9030:
      // todo: audio (VRC7a)
      break;
  }
  return true;
}

void map_vrc7_load()
{
  map_vrc7* reg = (map_vrc7*)map_reg();
  mn_rom rom = mn_rom_get();
  switch (rom->submapper) {
    case 1: reg->a43_mask = 0x0008; break; // VRC7b
    case 2: reg->a43_mask = 0x0010; break; // VRC7a
    default: reg->a43_mask = 0x0018; break; // both
  }
  map_set_cpu_cyc_cb(map_vrc_cpu_cyc);
  map_set_cpu_write_cb(map_vrc7_cpu_write);
  map_vrc7_update();
}
