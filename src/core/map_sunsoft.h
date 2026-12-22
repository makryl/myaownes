#pragma once

#include "map_internal.h"

typedef struct
{
  uint irq_counter;
  u8 irq_latch;
  u8 irq_enabled;
  u8 prg;
  u8 chr0;
  u8 chr1;
  u8 chr2;
  u8 chr3;
  u8 mirror;
} map_sunsoft3;
static_assert(sizeof(map_sunsoft3) <= MAP_REG_SIZE);

static void map_sunsoft3_update()
{
  map_sunsoft3* reg = (map_sunsoft3*)map_reg();
  map_prg_rom_page_16k(reg->prg, 2);
  map_chr_page_2k(reg->chr0, 0);
  map_chr_page_2k(reg->chr1, 1);
  map_chr_page_2k(reg->chr2, 2);
  map_chr_page_2k(reg->chr3, 3);
  switch (reg->mirror) {
    case 0: map_ciram_vert_mirror(); break;
    case 1: map_ciram_horiz_mirror(); break;
    case 2: map_ciram_single_low(); break;
    case 3: map_ciram_single_high(); break;
  }
}

static bool map_sunsoft3_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_sunsoft3* reg = (map_sunsoft3*)map_reg();
  bool irq_ack = (addr & 0x8800);
  switch (addr & 0xF800) {
    case 0x8800:
      reg->chr0 = val & 0x3F;
      map_sunsoft3_update();
      break;
    case 0x9800:
      reg->chr1 = val & 0x3F;
      map_sunsoft3_update();
      break;
    case 0xA800:
      reg->chr2 = val & 0x3F;
      map_sunsoft3_update();
      break;
    case 0xB800:
      reg->chr3 = val & 0x3F;
      map_sunsoft3_update();
      break;
    case 0xC800:
      if (reg->irq_latch) {
        reg->irq_counter = (reg->irq_counter & 0xFF00) | val;
        reg->irq_latch = 0;
      } else {
        reg->irq_counter = (reg->irq_counter & 0x00FF) | (val << 8);
        reg->irq_latch = 1;
      }
      break;
    case 0xD800:
      reg->irq_enabled = (val & 0x10);
      irq_ack = false;
      break;
    case 0xE800:
      reg->mirror = (val & 3);
      map_sunsoft3_update();
      break;
    case 0xF800:
      reg->prg = (val & 0x0F);
      map_sunsoft3_update();
      break;
  }
  if (irq_ack) {
    map_irq(false);
  }
  return true;
}

static void map_sunsoft3_cpu_cyc()
{
  map_sunsoft3* reg = (map_sunsoft3*)map_reg();
  if (reg->irq_enabled) {
    if (reg->irq_counter == 0) {
      reg->irq_counter = 0xFFFF;
      reg->irq_enabled = 0;
      reg->irq_latch = 0;
      map_irq(true);
    } else {
      --reg->irq_counter;
    }
  }
}

void map_sunsoft3_load()
{
  map_set_cpu_cyc_cb(map_sunsoft3_cpu_cyc);
  map_set_cpu_write_cb(map_sunsoft3_cpu_write);
  map_sunsoft3_update();
}

typedef struct
{
  uint timer;
  u8 has_prg_ext;
  u8 prg_ext;
  u8 wram_enabled;
  u8 ctrl;
  u8 nt0;
  u8 nt1;
  u8 chr0;
  u8 chr1;
  u8 chr2;
  u8 chr3;
  u8 prg;
} map_sunsoft4;
static_assert(sizeof(map_sunsoft4) <= MAP_REG_SIZE);

static void map_sunsoft4_update_nt()
{
  map_sunsoft4* reg = (map_sunsoft4*)map_reg();
  bool use_chr = (reg->ctrl & 0x10);
  uint sp0 = use_chr ? reg->nt0 : 0;
  uint sp1 = use_chr ? reg->nt1 : 1;
  switch (reg->ctrl & 3) {
    case 0:
      map_nt_page(sp0, 0x8, use_chr);
      map_nt_page(sp1, 0x9, use_chr);
      map_nt_page(sp0, 0xA, use_chr);
      map_nt_page(sp1, 0xB, use_chr);
      break;
    case 1:
      map_nt_page(sp0, 0x8, use_chr);
      map_nt_page(sp0, 0x9, use_chr);
      map_nt_page(sp1, 0xA, use_chr);
      map_nt_page(sp1, 0xB, use_chr);
      break;
    case 2:
      map_nt_page(sp0, 0x8, use_chr);
      map_nt_page(sp0, 0x9, use_chr);
      map_nt_page(sp0, 0xA, use_chr);
      map_nt_page(sp0, 0xB, use_chr);
      break;
    case 3:
      map_nt_page(sp1, 0x8, use_chr);
      map_nt_page(sp1, 0x9, use_chr);
      map_nt_page(sp1, 0xA, use_chr);
      map_nt_page(sp1, 0xB, use_chr);
      break;
  }
}

static void map_sunsoft4_update_chr()
{
  map_sunsoft4* reg = (map_sunsoft4*)map_reg();
  map_chr_page_2k(reg->chr0, 0);
  map_chr_page_2k(reg->chr1, 1);
  map_chr_page_2k(reg->chr2, 2);
  map_chr_page_2k(reg->chr3, 3);
}

static void map_sunsoft4_update_prg()
{
  map_sunsoft4* reg = (map_sunsoft4*)map_reg();
  if (reg->wram_enabled) {
    map_prg_ram_page_8k(0, 3, false);
  } else {
    map_prg_clear_page_8k(3);
  }
  map_prg_rom_page_16k(reg->prg, 2);
}

static bool map_sunsoft4_cpu_read(uint addr, uint*, bool)
{
  if (addr >= 0x8000 && addr <= 0xBFFF) {
    map_sunsoft4* reg = (map_sunsoft4*)map_reg();
    if (reg->prg_ext && !reg->timer) {
      return true;
    }
  }
  return false;
}

static bool map_sunsoft4_cpu_write(uint addr, uint val)
{
  map_sunsoft4* reg = (map_sunsoft4*)map_reg();
  if (!reg->wram_enabled && addr >= 0x6000 && addr < 0x7FFF) {
    reg->timer = 1024 * 105;
    return true;
  }
  if (addr < 0x8000) {
    return false;
  }
  switch (addr & 0xF000) {
    case 0x8000:
      reg->chr0 = val;
      map_sunsoft4_update_chr();
      break;
    case 0x9000:
      reg->chr1 = val;
      map_sunsoft4_update_chr();
      break;
    case 0xA000:
      reg->chr2 = val;
      map_sunsoft4_update_chr();
      break;
    case 0xB000:
      reg->chr3 = val;
      map_sunsoft4_update_chr();
      break;
    case 0xC000:
      reg->nt0 = (val | 0x80);
      map_sunsoft4_update_nt();
      break;
    case 0xD000:
      reg->nt1 = (val | 0x80);
      map_sunsoft4_update_nt();
      break;
    case 0xE000:
      reg->ctrl = val;
      map_sunsoft4_update_nt();
      break;
    case 0xF000: {
      reg->wram_enabled = (val & 0x10);
      if (reg->has_prg_ext) {
        reg->prg_ext = !(val & 0x08);
        reg->prg = (val & 0x07) | (reg->prg_ext ? 0x08 : 0);
      } else {
        reg->prg = (val & 0x0F);
      }
      map_sunsoft4_update_prg();
      break;
    }
  }
  return true;
}

static void map_sunsoft4_cpu_cyc()
{
  map_sunsoft4* reg = (map_sunsoft4*)map_reg();
  if (reg->timer) {
    --reg->timer;
  }
}

void map_sunsoft4_load()
{
  map_sunsoft4* reg = (map_sunsoft4*)map_reg();
  mn_rom rom = mn_rom_get();
  reg->has_prg_ext = (rom->submapper == 1);
  if (reg->has_prg_ext) {
    map_prg_rom_page_16k(0x07, 3);
    map_set_cpu_cyc_cb(map_sunsoft4_cpu_cyc);
    map_set_cpu_read_cb(map_sunsoft4_cpu_read);
  }
  map_set_cpu_write_cb(map_sunsoft4_cpu_write);
  map_sunsoft4_update_prg();
  map_sunsoft4_update_chr();
  map_sunsoft4_update_nt();
}

typedef struct
{
  uint irq_counter;
  u8 irq_enabled;
  u8 irq_counter_enabled;
  u8 command;
  u8 chr[8];
  u8 prg[4];
  u8 prg_use_ram;
  u8 prg_ram_disabled;
  u8 mirror;
} map_sunsoft_fme7;
static_assert(sizeof(map_sunsoft_fme7) <= MAP_REG_SIZE);

static void map_sunsoft_fme7_update()
{
  map_sunsoft_fme7* reg = (map_sunsoft_fme7*)map_reg();
  if (reg->prg_use_ram) {
    if (reg->prg_ram_disabled) {
      map_prg_clear_page_8k(3);
    } else {
      map_prg_ram_page_8k(reg->prg[0], 3, false);
    }
  } else {
    map_prg_rom_page_8k(reg->prg[0], 3);
  }
  map_prg_rom_page_8k(reg->prg[1], 4);
  map_prg_rom_page_8k(reg->prg[2], 5);
  map_prg_rom_page_8k(reg->prg[3], 6);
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

static bool map_sunsoft_fme7_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_sunsoft_fme7* reg = (map_sunsoft_fme7*)map_reg();
  mn_rom rom = mn_rom_get();
  switch (addr & 0xE000) {
    case 0x8000: reg->command = (val & 0x0F); break;
    case 0xA000:
      switch (reg->command) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x6:
        case 0x7:
          reg->chr[reg->command] = val;
          map_sunsoft_fme7_update();
          break;
        case 0x8:
          reg->prg_use_ram = (val & 0x40); //
          reg->prg_ram_disabled = !(val & 0x80) && (rom->prg_ram_size == 8 * 1024); //
        case 0x9:
        case 0xA:
        case 0xB:
          reg->prg[reg->command - 8] = (val & 0x3F);
          map_sunsoft_fme7_update();
          break;
        case 0xC:
          reg->mirror = (val & 0x03);
          map_sunsoft_fme7_update();
          break;
        case 0xD:
          reg->irq_counter_enabled = (val >> 7);
          reg->irq_enabled = (val & 1);
          map_irq(false);
          break;
        case 0xE: reg->irq_counter = (reg->irq_counter & 0xFF00) | val; break;
        case 0xF: reg->irq_counter = (reg->irq_counter & 0x00FF) | (val << 8); break;
      }
      break;
  }
  return true;
}

static void map_sunsoft_fme7_cpu_cyc()
{
  map_sunsoft_fme7* reg = (map_sunsoft_fme7*)map_reg();
  if (reg->irq_counter_enabled) {
    if (reg->irq_counter == 0) {
      reg->irq_counter = 0xFFFF;
      if (reg->irq_enabled) {
        map_irq(true);
      }
    } else {
      --reg->irq_counter;
    }
  }
}

void map_sunsoft_fme7_load()
{
  map_set_cpu_cyc_cb(map_sunsoft_fme7_cpu_cyc);
  map_set_cpu_write_cb(map_sunsoft_fme7_cpu_write);
  map_sunsoft_fme7_update();
  // todo: audio
}
