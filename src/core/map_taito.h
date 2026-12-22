#pragma once

#include "map_internal.h"

typedef struct
{
  u8 prg0;
  u8 prg1;
  u8 chr0;
  u8 chr1;
  u8 chr4;
  u8 chr5;
  u8 chr6;
  u8 chr7;
  u8 mirror;
} map_taito_tc0190;
static_assert(sizeof(map_taito_tc0190) <= MAP_REG_SIZE);

static void map_taito_tc0190_update()
{
  map_taito_tc0190* reg = (map_taito_tc0190*)map_reg();
  map_prg_rom_page_8k(reg->prg0, 4);
  map_prg_rom_page_8k(reg->prg1, 5);
  map_chr_page_2k(reg->chr0, 0);
  map_chr_page_2k(reg->chr1, 1);
  map_chr_page_1k(reg->chr4, 4);
  map_chr_page_1k(reg->chr5, 5);
  map_chr_page_1k(reg->chr6, 6);
  map_chr_page_1k(reg->chr7, 7);
  if (reg->mirror) {
    map_ciram_horiz_mirror();
  } else {
    map_ciram_vert_mirror();
  }
}

static bool map_taito_tc0190_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_taito_tc0190* reg = (map_taito_tc0190*)map_reg();
  switch (addr & 0xA003) {
    case 0x8000:
      reg->mirror = (val & 0x40);
      reg->prg0 = (val & 0x3F);
      map_taito_tc0190_update();
      break;
    case 0x8001:
      reg->prg1 = (val & 0x3F);
      map_taito_tc0190_update();
      break;
    case 0x8002:
      reg->chr0 = val;
      map_taito_tc0190_update();
      break;
    case 0x8003:
      reg->chr1 = val;
      map_taito_tc0190_update();
      break;
    case 0xA000:
      reg->chr4 = val;
      map_taito_tc0190_update();
      break;
    case 0xA001:
      reg->chr5 = val;
      map_taito_tc0190_update();
      break;
    case 0xA002:
      reg->chr6 = val;
      map_taito_tc0190_update();
      break;
    case 0xA003:
      reg->chr7 = val;
      map_taito_tc0190_update();
      break;
  }
  return true;
}

void map_taito_tc0190_load()
{
  map_set_cpu_write_cb(map_taito_tc0190_cpu_write);
  map_taito_tc0190_update();
}

typedef struct
{
  uint irq_addr;
  u8 irq_filter;
  u8 irq_counter;
  u8 irq_latch;
  u8 irq_reload;
  u8 irq_enabled;
  u8 irq_delay;
  u8 prg0;
  u8 prg1;
  u8 chr0;
  u8 chr1;
  u8 chr4;
  u8 chr5;
  u8 chr6;
  u8 chr7;
  u8 mirror;
} map_taito_tc0690;
static_assert(sizeof(map_taito_tc0690) <= MAP_REG_SIZE);

static void map_taito_tc0690_update()
{
  map_taito_tc0690* reg = (map_taito_tc0690*)map_reg();
  map_prg_rom_page_8k(reg->prg0, 4);
  map_prg_rom_page_8k(reg->prg1, 5);
  map_chr_page_2k(reg->chr0, 0);
  map_chr_page_2k(reg->chr1, 1);
  map_chr_page_1k(reg->chr4, 4);
  map_chr_page_1k(reg->chr5, 5);
  map_chr_page_1k(reg->chr6, 6);
  map_chr_page_1k(reg->chr7, 7);
  if (reg->mirror) {
    map_ciram_horiz_mirror();
  } else {
    map_ciram_vert_mirror();
  }
}

static bool map_taito_tc0690_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_taito_tc0690* reg = (map_taito_tc0690*)map_reg();
  switch (addr & 0xE003) {
    case 0x8000:
      reg->prg0 = val;
      map_taito_tc0690_update();
      break;
    case 0x8001:
      reg->prg1 = val;
      map_taito_tc0690_update();
      break;
    case 0x8002:
      reg->chr0 = val;
      map_taito_tc0690_update();
      break;
    case 0x8003:
      reg->chr1 = val;
      map_taito_tc0690_update();
      break;
    case 0xA000:
      reg->chr4 = val;
      map_taito_tc0690_update();
      break;
    case 0xA001:
      reg->chr5 = val;
      map_taito_tc0690_update();
      break;
    case 0xA002:
      reg->chr6 = val;
      map_taito_tc0690_update();
      break;
    case 0xA003:
      reg->chr7 = val;
      map_taito_tc0690_update();
      break;
    case 0xC000: reg->irq_latch = (val ^ 0xFF); break;
    case 0xC001: reg->irq_reload = true; break;
    case 0xC002: reg->irq_enabled = true; break;
    case 0xC003:
      reg->irq_enabled = false;
      map_irq(false);
      break;
    case 0xE000:
      reg->mirror = (val & 0x40);
      map_taito_tc0690_update();
      break;
  }
  return false;
}

static void map_taito_tc0690_ppu_addr(uint addr)
{
  map_taito_tc0690* reg = (map_taito_tc0690*)map_reg();
  reg->irq_addr = addr;
}

static void map_taito_tc0690_cpu_cyc()
{
  map_taito_tc0690* reg = (map_taito_tc0690*)map_reg();
  if (reg->irq_delay > 0) {
    if (--reg->irq_delay == 0) {
      map_irq(true);
    }
  }
  if (reg->irq_addr & 0x1000) {
    if (reg->irq_filter == 0) {
      // IRQ similar to RAMBO-1 (or MMC3, but filter on CPU)
      if (reg->irq_counter == 0 || reg->irq_reload) {
        reg->irq_counter = reg->irq_latch;
      } else {
        --reg->irq_counter;
      }
      if (reg->irq_counter == 0 && reg->irq_enabled) {
        // nesdev says 4, but 19-23 works fine (numbers also depends on irq_filter=5)
        reg->irq_delay = mn_rom_get()->submapper == 1 ? 5 : 21;
      }
      reg->irq_reload = false;
    }
    reg->irq_filter = 5;
  } else if (reg->irq_filter > 0) {
    --reg->irq_filter;
  }
}

void map_taito_tc0690_load()
{
  map_set_cpu_cyc_cb(map_taito_tc0690_cpu_cyc);
  map_set_cpu_write_cb(map_taito_tc0690_cpu_write);
  map_set_ppu_addr_cb(map_taito_tc0690_ppu_addr);
  map_taito_tc0690_update();
}

typedef struct
{
  u8 ram_enabled;
  u8 alt_mirror;
  u8 chr[8];
  u8 prg0;
  u8 prg1;
  u8 prg2;
  u8 mirror;
} map_taito_x1005;
static_assert(sizeof(map_taito_x1005) <= MAP_REG_SIZE);

static void map_taito_x1005_update()
{
  map_taito_x1005* reg = (map_taito_x1005*)map_reg();
  map_prg_rom_page_8k(reg->prg0, 4);
  map_prg_rom_page_8k(reg->prg1, 5);
  map_prg_rom_page_8k(reg->prg2, 6);
  map_chr_page_2k(reg->chr[0], 0);
  map_chr_page_2k(reg->chr[1], 1);
  if (reg->alt_mirror) {
    map_ciram_page(reg->chr[2], 0x8);
    map_ciram_page(reg->chr[2], 0x9);
    map_ciram_page(reg->chr[3], 0xA);
    map_ciram_page(reg->chr[3], 0xB);
  } else {
    if (reg->mirror) {
      map_ciram_vert_mirror();
    } else {
      map_ciram_horiz_mirror();
    }
  }
  map_chr_page_1k(reg->chr[4], 4);
  map_chr_page_1k(reg->chr[5], 5);
  map_chr_page_1k(reg->chr[6], 6);
  map_chr_page_1k(reg->chr[7], 7);
}

static bool map_taito_x1005_cpu_read(uint addr, uint* val, bool)
{
  map_taito_x1005* reg = (map_taito_x1005*)map_reg();
  if (reg->ram_enabled && (addr & 0xFF00) == 0x7F00) {
    mn_rom rom = mn_rom_get();
    *val = rom->prg_ram[addr & 0x7F];
    return true;
  }
  return false;
}

static bool map_taito_x1005_cpu_write(uint addr, uint val)
{
  map_taito_x1005* reg = (map_taito_x1005*)map_reg();
  if (reg->ram_enabled && (addr & 0xFF00) == 0x7F00) {
    mn_rom rom = mn_rom_get();
    rom->prg_ram[addr & 0x7F] = val;
    return true;
  }
  switch (addr & 0xFF7F) {
    case 0x7E70:
      if (reg->alt_mirror) {
        reg->chr[2] = (val >> 7);
        val &= 0x7F;
      }
      reg->chr[0] = (val >> 1);
      map_taito_x1005_update();
      return true;
    case 0x7E71:
      if (reg->alt_mirror) {
        reg->chr[3] = (val >> 7);
        val &= 0x7F;
      }
      reg->chr[1] = (val >> 1);
      map_taito_x1005_update();
      return true;
    case 0x7E72:
      reg->chr[4] = val;
      map_taito_x1005_update();
      return true;
    case 0x7E73:
      reg->chr[5] = val;
      map_taito_x1005_update();
      return true;
    case 0x7E74:
      reg->chr[6] = val;
      map_taito_x1005_update();
      return true;
    case 0x7E75:
      reg->chr[7] = val;
      map_taito_x1005_update();
      return true;
    case 0x7E76:
      if (!reg->alt_mirror) {
        reg->mirror = (val & 1);
        map_taito_x1005_update();
      }
      return true;
    case 0x7E78:
    case 0x7E79: reg->ram_enabled = (val == 0xA3); return true;
    case 0x7E7A:
    case 0x7E7B:
      reg->prg0 = val;
      map_taito_x1005_update();
      return true;
    case 0x7E7C:
    case 0x7E7D:
      reg->prg1 = val;
      map_taito_x1005_update();
      return true;
    case 0x7E7E:
    case 0x7E7F:
      reg->prg2 = val;
      map_taito_x1005_update();
      return true;
  }
  return false;
}

void map_taito_x1005_load()
{
  map_prg_clear_page_8k(3);
  map_set_cpu_read_cb(map_taito_x1005_cpu_read);
  map_set_cpu_write_cb(map_taito_x1005_cpu_write);
  map_taito_x1005_update();
}

void map_taito_x1005a_load()
{
  map_taito_x1005* reg = (map_taito_x1005*)map_reg();
  reg->alt_mirror = true;
  map_taito_x1005_load();
}

typedef struct
{
  u8 chr[6];
  u8 chr_inverse;
  u8 ram[3];
  u8 prg[3];
  u8 mirror;
} map_taito_x1017;
static_assert(sizeof(map_taito_x1017) <= MAP_REG_SIZE);

static void map_taito_x1017_update()
{
  map_taito_x1017* reg = (map_taito_x1017*)map_reg();
  map_prg_rom_page_8k(reg->prg[0], 4);
  map_prg_rom_page_8k(reg->prg[1], 5);
  map_prg_rom_page_8k(reg->prg[2], 6);
  if (reg->ram[0]) {
    map_prg_ram_page_2k(0, 12, false);
  } else {
    map_prg_clear_page_2k(12);
  }
  if (reg->ram[1]) {
    map_prg_ram_page_2k(1, 13, false);
  } else {
    map_prg_clear_page_2k(13);
  }
  if (reg->ram[2]) {
    map_prg_ram_page_1k(4, 28, false);
  } else {
    map_prg_clear_page_1k(28);
  }
  if (reg->chr_inverse) {
    map_chr_page_2k(reg->chr[0] >> 1, 2);
    map_chr_page_2k(reg->chr[1] >> 1, 3);
    map_chr_page_1k(reg->chr[2], 0);
    map_chr_page_1k(reg->chr[3], 1);
    map_chr_page_1k(reg->chr[4], 2);
    map_chr_page_1k(reg->chr[5], 3);
  } else {
    map_chr_page_2k(reg->chr[0] >> 1, 0);
    map_chr_page_2k(reg->chr[1] >> 1, 1);
    map_chr_page_1k(reg->chr[2], 4);
    map_chr_page_1k(reg->chr[3], 5);
    map_chr_page_1k(reg->chr[4], 6);
    map_chr_page_1k(reg->chr[5], 7);
  }
  if (reg->mirror) {
    map_ciram_vert_mirror();
  } else {
    map_ciram_horiz_mirror();
  }
}

static uint map_taito_x1017_reverse_bits(u8 val)
{
  uint b0 = (val & 0x01) << 7;
  uint b1 = (val & 0x02) << 5;
  uint b2 = (val & 0x04) << 3;
  uint b3 = (val & 0x08) << 1;
  uint b4 = (val & 0x10) >> 1;
  uint b5 = (val & 0x20) >> 3;
  uint b6 = (val & 0x40) >> 5;
  uint b7 = (val & 0x80) >> 7;
  return b0 | b1 | b2 | b3 | b4 | b5 | b6 | b7;
}

static bool map_taito_x1017_cpu_read(uint addr, uint* val, bool)
{
  map_taito_x1017* reg = (map_taito_x1017*)map_reg();
  if ((addr >= 0x6000 && addr <= 0x67FF && !reg->ram[0]) || (addr >= 0x6800 && addr <= 0x6FFF && !reg->ram[1])
      || (addr >= 0x7000 && addr <= 0x73FF && !reg->ram[2]) || (addr >= 0x7400 && addr <= 0x7FFF))
  {
    *val = 0; // must return 0 instead of openbus when ram disabled
    return true;
  }
  return false;
}

static bool map_taito_x1017_cpu_write(uint addr, uint val)
{
  map_taito_x1017* reg = (map_taito_x1017*)map_reg();
  switch (addr & 0xFF7F) {
    case 0x7E70:
    case 0x7E71:
    case 0x7E72:
    case 0x7E73:
    case 0x7E74:
    case 0x7E75:
      reg->chr[addr & 7] = val;
      map_taito_x1017_update();
      return true;
    case 0x7E76:
      reg->mirror = (val & 1);
      reg->chr_inverse = (val & 2);
      map_taito_x1017_update();
      return true;
    case 0x7E77:
      reg->ram[0] = (val == 0xCA);
      map_taito_x1017_update();
      return true;
    case 0x7E78:
      reg->ram[1] = (val == 0x69);
      map_taito_x1017_update();
      return true;
    case 0x7E79:
      reg->ram[2] = (val == 0x84);
      map_taito_x1017_update();
      return true;
    case 0x7E7A:
      reg->prg[0] = (map_taito_x1017_reverse_bits(val) >> 2);
      map_taito_x1017_update();
      return true;
    case 0x7E7B:
      reg->prg[1] = (map_taito_x1017_reverse_bits(val) >> 2);
      map_taito_x1017_update();
      return true;
    case 0x7E7C:
      reg->prg[2] = (map_taito_x1017_reverse_bits(val) >> 2);
      map_taito_x1017_update();
      return true;
    case 0x7E7D:
    case 0x7E7E:
    case 0x7E7F:
      // irq not used in real games
      break;
  }
  return false;
}

void map_taito_x1017_load()
{
  map_prg_clear_page_8k(3);
  map_set_cpu_read_cb(map_taito_x1017_cpu_read);
  map_set_cpu_write_cb(map_taito_x1017_cpu_write);
  map_taito_x1017_update();
}
