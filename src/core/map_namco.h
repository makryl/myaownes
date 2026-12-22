#pragma once

#include "map_internal.h"

typedef struct
{
  uint irq_counter;
  u8 ctrl;
  u8 addr;
  u8 namco_175;
  u8 namco_340;
  u8 prg0;
  u8 prg1;
  u8 prg2;
  u8 mirror;
  u8 chr[12];
  u8 data[0x80]; // todo: save this to ".sav" or map this to prg-ram?
} map_namco_163;
static_assert(sizeof(map_namco_163) <= MAP_REG_SIZE);

static void map_namco_163_update()
{
  map_namco_163* reg = (map_namco_163*)map_reg();
  map_prg_rom_page_8k(reg->prg0, 4);
  map_prg_rom_page_8k(reg->prg1, 5);
  map_prg_rom_page_8k(reg->prg2, 6);
  if (reg->namco_175 || reg->namco_340) {
    for (uint i = 0; i < 8; ++i) {
      map_chr_page_1k(reg->chr[i], i);
    }
  } else {
    for (uint i = 0; i < 12; ++i) {
      bool use_ciram = false; // todo: fix rom+ram
      if (reg->chr[i] >= 0xE0) {
        if (i < 4) {
          use_ciram = !(reg->ctrl & 0x40);
        } else if (i < 8) {
          use_ciram = !(reg->ctrl & 0x80);
        } else {
          use_ciram = true;
        }
      }
      map_nt_page(use_ciram ? (reg->chr[i] & 1) : reg->chr[i], i, !use_ciram);
    }
  }
  if (reg->namco_340) {
    switch (reg->mirror) {
      case 0: map_ciram_single_low(); break;
      case 1: map_ciram_vert_mirror(); break;
      case 2: map_ciram_single_high(); break;
      case 3: map_ciram_horiz_mirror(); break;
    }
  }
}

static bool map_namco_163_cpu_read(uint addr, uint* val, bool trace)
{
  map_namco_163* reg = (map_namco_163*)map_reg();
  switch (addr & 0xF800) {
    case 0x4800:
      *val = reg->data[reg->addr & 0x7F];
      if ((reg->addr & 0x80) && reg->addr < 0xFF && !trace) {
        ++reg->addr;
      }
      return true;
    case 0x5000: *val = (reg->irq_counter & 0x00FF); return true;
    case 0x5800: *val = ((reg->irq_counter & 0xFF00) >> 8); return true;
  }
  return false;
}

static bool map_namco_163_cpu_write(uint addr, uint val)
{
  if (addr < 0x4800 || (addr >= 0x6000 && addr <= 0x7FFF)) {
    return false;
  }
  map_namco_163* reg = (map_namco_163*)map_reg();
  switch (addr & 0xF800) {
    case 0x4800:
      if (!reg->namco_175 && !reg->namco_340) {
        reg->data[reg->addr & 0x7F] = val;
        if ((reg->addr & 0x80) && reg->addr < 0xFF) {
          ++reg->addr;
        }
      }
      break;
    case 0x5000:
      if (!reg->namco_175 && !reg->namco_340) {
        reg->irq_counter = (reg->irq_counter & 0xFF00) | val;
        map_irq(false);
      }
      break;
    case 0x5800:
      if (!reg->namco_175 && !reg->namco_340) {
        reg->irq_counter = (reg->irq_counter & 0x00FF) | (val << 8);
        map_irq(false);
      }
      break;
    case 0x8000:
    case 0x8800:
    case 0x9000:
    case 0x9800:
    case 0xA000:
    case 0xA800:
    case 0xB000:
    case 0xB800:
    case 0xC000:
      if (reg->namco_175) {
        // ram enable?
      }
    case 0xC800:
    case 0xD000:
    case 0xD800:
      reg->chr[(addr & 0x7800) >> 11] = val;
      map_namco_163_update();
      break;
    case 0xE000:
      reg->prg0 = (val & 0x3F);
      reg->mirror = (val >> 6);
      // todo: audio: val & 0x40, pin 22: val & 0x80
      map_namco_163_update();
      break;
    case 0xE800:
      reg->prg1 = (val & 0x3F);
      reg->ctrl = val & 0xC0;
      map_namco_163_update();
      break;
    case 0xF000:
      reg->prg2 = (val & 0x3F);
      map_namco_163_update();
      // $3F replaces CHR bank output with audio state debug info
      // todo: audio? pin 44: val & 0x40, val & 0x80
      break;
    case 0xF800:
      if (!reg->namco_175 && !reg->namco_340) {
        reg->addr = val;
        // write protect not needed
      }
      break;
  }
  return true;
}

static void map_namco_163_cpu_cyc()
{
  map_namco_163* reg = (map_namco_163*)map_reg();
  if (reg->irq_counter & 0x8000) {
    if (reg->irq_counter == 0xFFFF) {
      reg->irq_counter = 0x7FFF;
      map_irq(true);
    } else {
      ++reg->irq_counter;
    }
  }
}

void map_namco_163_load()
{
  map_set_cpu_cyc_cb(map_namco_163_cpu_cyc);
  map_set_cpu_read_cb(map_namco_163_cpu_read);
  map_set_cpu_write_cb(map_namco_163_cpu_write);
  map_namco_163_update();
}

void map_namco_175_340_load()
{
  map_namco_163* reg = (map_namco_163*)map_reg();
  mn_rom rom = mn_rom_get();
  switch (rom->submapper) {
    case 0:
      reg->namco_175 = (rom->prg_ram_size || rom->prg_sram_size);
      reg->namco_340 = !reg->namco_175;
      break;
    case 1: reg->namco_175 = true; break;
    case 2: reg->namco_340 = true; break;
  }
  map_set_cpu_write_cb(map_namco_163_cpu_write);
  map_namco_163_update();
}

typedef struct
{
  u8 ctrl;
  u8 no_prg;
  u8 is_3446;
  u8 is_3433;
  u8 is_3453;
  u8 is_3425;
  u8 chr[8];
  u8 prg0;
  u8 prg1;
  u8 mirror;
} map_namco_108;
static_assert(sizeof(map_namco_108) <= MAP_REG_SIZE);

static void map_namco_108_update()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  map_chr_page_2k(reg->chr[0], 0);
  map_chr_page_2k(reg->chr[1], 1);
  if (reg->is_3446) {
    map_chr_page_2k(reg->chr[2], 2);
    map_chr_page_2k(reg->chr[3], 3);
  } else {
    if (reg->is_3425) {
      map_ciram_page(reg->chr[2], 0x8);
      map_ciram_page(reg->chr[2], 0x9);
      map_ciram_page(reg->chr[3], 0xA);
      map_ciram_page(reg->chr[3], 0xB);
    }
    map_chr_page_1k(reg->chr[4], 4);
    map_chr_page_1k(reg->chr[5], 5);
    map_chr_page_1k(reg->chr[6], 6);
    map_chr_page_1k(reg->chr[7], 7);
  }
  if (!reg->no_prg) {
    map_prg_rom_page_8k(reg->prg0, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
  }
}

static void map_namco_108_update_mirror()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  if (reg->is_3453) {
    if (reg->mirror) {
      map_ciram_single_high();
    } else {
      map_ciram_single_low();
    }
  }
}

static bool map_namco_108_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_namco_108* reg = (map_namco_108*)map_reg();
  switch (addr & 0xE001) {
    case 0x8000: reg->ctrl = val; break;
    case 0x8001:
      if (reg->is_3446) {
        switch (reg->ctrl & 7) {
          case 2: reg->chr[0] = (val & 0x3F); break;
          case 3: reg->chr[1] = (val & 0x3F); break;
          case 4: reg->chr[2] = (val & 0x3F); break;
          case 5: reg->chr[3] = (val & 0x3F); break;
          case 6: reg->prg0 = (val & 0x3F); break;
          case 7: reg->prg1 = (val & 0x3F); break;
        }
      } else {
        uint chr_sup = (reg->is_3433 || reg->is_3453) ? 0x40 : 0;
        switch (reg->ctrl & 7) {
          case 0:
            reg->chr[0] = ((val & 0x3F) >> 1);
            if (reg->is_3425) {
              reg->chr[2] = (val & 0x20 ? 1 : 0);
            }
            break;
          case 1:
            reg->chr[1] = ((val & 0x3F) >> 1);
            if (reg->is_3425) {
              reg->chr[3] = (val & 0x20 ? 1 : 0);
            }
            break;
          case 2: reg->chr[4] = (chr_sup | (val & 0x3F)); break;
          case 3: reg->chr[5] = (chr_sup | (val & 0x3F)); break;
          case 4: reg->chr[6] = (chr_sup | (val & 0x3F)); break;
          case 5: reg->chr[7] = (chr_sup | (val & 0x3F)); break;
          case 6: reg->prg0 = (val & 0x0F); break;
          case 7: reg->prg1 = (val & 0x0F); break;
        }
      }
      map_namco_108_update();
      break;
  }
  if (reg->is_3453) {
    reg->mirror = (val & 0x40);
    map_namco_108_update_mirror();
  }
  return true;
}

void map_namco_108_load()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  mn_rom rom = mn_rom_get();
  reg->no_prg = (rom->submapper == 1);
  map_set_cpu_write_cb(map_namco_108_cpu_write);
  map_namco_108_update();
}

void map_namco_3446_load()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  reg->is_3446 = true;
  map_set_cpu_write_cb(map_namco_108_cpu_write);
  map_namco_108_update();
}

void map_namco_3433_load()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  reg->is_3433 = true;
  map_set_cpu_write_cb(map_namco_108_cpu_write);
  map_namco_108_update();
}

void map_namco_3453_load()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  reg->is_3453 = true;
  map_set_cpu_write_cb(map_namco_108_cpu_write);
  map_namco_108_update();
  map_namco_108_update_mirror();
}

void map_namco_3425_load()
{
  map_namco_108* reg = (map_namco_108*)map_reg();
  reg->is_3425 = true;
  map_set_cpu_write_cb(map_namco_108_cpu_write);
  map_namco_108_update();
}
