#pragma once

#include "map_internal.h"
#include "map_namco.h"
#include "map_sunsoft.h"
#include "map_taito.h"
#include "map_rainbow.h"
#include "map_vrc.h"

typedef struct
{
  u8 select;
  u8 mirror_mode;
  u8 bank_mode;
  u8 bank_mask;
  u8 outer_bank;
  u8 prg_page;
  u8 chr_page;
} map_action53;
static_assert(sizeof(map_action53) <= MAP_REG_SIZE);

static void map_action53_update()
{
  map_action53* reg = (map_action53*)map_reg();
  switch (reg->mirror_mode) {
    case 0: map_ciram_single_low(); break;
    case 1: map_ciram_single_high(); break;
    case 2: map_ciram_vert_mirror(); break;
    case 3: map_ciram_horiz_mirror(); break;
  }
  if (reg->bank_mode < 2) {
    map_prg_rom_page_32k((reg->outer_bank & ~reg->bank_mask) | (reg->prg_page & reg->bank_mask), 1);
  } else {
    uint mask_16k = ((reg->bank_mask << 1) | 1);
    uint outer_16k = (reg->outer_bank << 1);
    uint outer_masked_16k = (outer_16k & ~mask_16k);
    uint page_masked_16k = (reg->prg_page & mask_16k);
    if (reg->bank_mode == 2) {
      map_prg_rom_page_16k(outer_16k | 0, 2);
      map_prg_rom_page_16k(outer_masked_16k | page_masked_16k, 3);
    } else {
      map_prg_rom_page_16k(outer_masked_16k | page_masked_16k, 2);
      map_prg_rom_page_16k(outer_16k | 1, 3);
    }
  }
  map_chr_page_8k(reg->chr_page, 0);
}

static bool map_action53_cpu_write(uint addr, uint val)
{
  map_action53* reg = (map_action53*)map_reg();
  if ((addr & 0xF000) == 0x5000) {
    reg->select = (val & 0x81);
    return true;
  } else if ((addr & 0x8000) == 0x8000) {
    if (reg->select == 0x80) {
      reg->mirror_mode = (val & 0x03);
      reg->bank_mode = (val & 0x0C) >> 2;
      uint outer_size = (val & 0x30) >> 4;
      reg->bank_mask = (1 << outer_size) - 1;
      map_action53_update();
    } else if (reg->select == 0x81) {
      reg->outer_bank = val;
      map_action53_update();
    } else {
      if ((reg->mirror_mode & 2) == 0) {
        reg->mirror_mode = (val & 0x10) >> 4;
      }
      if (reg->select) {
        reg->prg_page = (val & 0x0F);
      } else {
        reg->chr_page = (val & 0x03);
      }
      map_action53_update();
    }
    return true;
  }
  return false;
}

static void map_action53_load(bool init)
{
  map_set_cpu_write_cb(map_action53_cpu_write);
  if (init) {
    map_action53* reg = (map_action53*)map_reg();
    reg->bank_mask = -1;
    reg->outer_bank = -1;
    reg->prg_page = -1;
  }
  map_action53_update();
}

typedef struct
{
  uint irq_reload_val;
  uint irq_counter;
  u8 irq_ctrl;
  u8 prg[3];
  u8 chr[8];
  u8 prg_ram;
  u8 mirror;
} map_jaleco_ss;
static_assert(sizeof(map_jaleco_ss) <= MAP_REG_SIZE);

static void map_jaleco_ss_update()
{
  map_jaleco_ss* reg = (map_jaleco_ss*)map_reg();
  for (uint i = 0; i < 3; ++i) {
    map_prg_rom_page_8k(reg->prg[i], i + 4);
  }
  if (reg->prg_ram & 1) {
    map_prg_ram_page_8k(0, 3, !(reg->prg_ram & 2));
  } else {
    map_prg_clear_page_8k(3);
  }
  for (uint i = 0; i < 8; ++i) {
    map_chr_page_1k(reg->chr[i], i);
  }
  switch (reg->mirror) {
    case 0: map_ciram_horiz_mirror(); break;
    case 1: map_ciram_vert_mirror(); break;
    case 2: map_ciram_single_low(); break;
    case 3: map_ciram_single_high(); break;
  }
}

static bool map_jaleco_ss_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_jaleco_ss* reg = (map_jaleco_ss*)map_reg();
  switch (addr & 0xF003) {
    case 0x8000:
    case 0x8002:
    case 0x9000: {
      uint idx = ((addr & 0x1000) >> 11) | ((addr & 0x02) >> 1);
      reg->prg[idx] = (reg->prg[idx] & 0x30) | (val & 0x0F);
      map_jaleco_ss_update();
      break;
    }
    case 0x8001:
    case 0x8003:
    case 0x9001: {
      uint idx = ((addr & 0x1000) >> 11) | ((addr & 0x02) >> 1);
      reg->prg[idx] = (reg->prg[idx] & 0x0F) | ((val & 0x03) << 4);
      map_jaleco_ss_update();
      break;
    }
    case 0x9002: {
      reg->prg_ram = val;
      map_jaleco_ss_update();
      break;
    }
    case 0xA000:
    case 0xA002:
    case 0xB000:
    case 0xB002:
    case 0xC000:
    case 0xC002:
    case 0xD000:
    case 0xD002: {
      uint idx = (((addr - 0xA000) & 0x3000) >> 11) | ((addr & 0x02) >> 1);
      reg->chr[idx] = (reg->chr[idx] & 0xF0) | (val & 0x0F);
      map_jaleco_ss_update();
      break;
    }
    case 0xA001:
    case 0xA003:
    case 0xB001:
    case 0xB003:
    case 0xC001:
    case 0xC003:
    case 0xD001:
    case 0xD003: {
      uint idx = (((addr - 0xA000) & 0x3000) >> 11) | ((addr & 0x02) >> 1);
      reg->chr[idx] = (reg->chr[idx] & 0x0F) | ((val & 0x0F) << 4);
      map_jaleco_ss_update();
      break;
    }
    case 0xE000: reg->irq_reload_val = (reg->irq_reload_val & 0xFFF0) | (val & 0x0F); break;
    case 0xE001: reg->irq_reload_val = (reg->irq_reload_val & 0xFF0F) | ((val & 0x0F) << 4); break;
    case 0xE002: reg->irq_reload_val = (reg->irq_reload_val & 0xF0FF) | ((val & 0x0F) << 8); break;
    case 0xE003: reg->irq_reload_val = (reg->irq_reload_val & 0x0FFF) | ((val & 0x0F) << 12); break;
    case 0xF000:
      reg->irq_counter = reg->irq_reload_val;
      map_irq(false);
      break;
    case 0xF001:
      reg->irq_ctrl = val;
      map_irq(false);
      break;
    case 0xF002:
      reg->mirror = (val & 0x03);
      map_jaleco_ss_update();
      break;
    case 0xF003:
      // todo: audio
      break;
  }
  return true;
}

static void map_jaleco_ss_cpu_cyc()
{
  map_jaleco_ss* reg = (map_jaleco_ss*)map_reg();
  if (reg->irq_ctrl & 0x01) {
    if ((reg->irq_ctrl & 0x08) && (reg->irq_counter & 0x000F) == 0) {
      reg->irq_counter |= 0x000F;
      map_irq(true);
    } else if ((reg->irq_ctrl & 0x04) && (reg->irq_counter & 0x00FF) == 0) {
      reg->irq_counter |= 0x00FF;
      map_irq(true);
    } else if ((reg->irq_ctrl & 0x02) && (reg->irq_counter & 0x0FFF) == 0) {
      reg->irq_counter |= 0x0FFF;
      map_irq(true);
    } else if (reg->irq_counter == 0) {
      reg->irq_counter = 0xFFFF;
      map_irq(true);
    } else {
      --reg->irq_counter;
    }
  }
}

static void map_jaleco_ss_load()
{
  map_set_cpu_write_cb(map_jaleco_ss_cpu_write);
  map_set_cpu_cyc_cb(map_jaleco_ss_cpu_cyc);
  map_jaleco_ss_update();
}

typedef struct
{
  uint irq_latch;
  uint irq_counter;
  u8 irq_enabled;
  u8 lz93d50;
  u8 prg_page;
  u8 outer_page;
  u8 mirror;
  u8 prg_ram_enabled;
  u8 chr[8];
  u8 has_outer_prg;
  u8 has_wram;
  u8 has_barcode;
  u8 has_eeprom128;
} map_bandai_fcg;
static_assert(sizeof(map_bandai_fcg) <= MAP_REG_SIZE);

static void map_bandai_fcg_update()
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  map_prg_rom_page_16k(reg->prg_page, 2);
  map_prg_rom_page_16k(reg->outer_page | 0x0F, 3);
  if (!reg->has_outer_prg && !reg->has_barcode) {
    for (uint i = 0; i < 8; ++i) {
      map_chr_page_1k(reg->chr[i], i);
    }
  }
  if (reg->lz93d50) {
    if (reg->has_wram) {
      if (reg->prg_ram_enabled) {
        map_prg_ram_page_8k(0, 3, false);
      } else {
        map_prg_clear_page_8k(3);
      }
    }
  }
  switch (reg->mirror) {
    case 0: map_ciram_vert_mirror(); break;
    case 1: map_ciram_horiz_mirror(); break;
    case 2: map_ciram_single_low(); break;
    case 3: map_ciram_single_high(); break;
  }
}

static bool map_bandai_fcg_cpu_read(uint addr, uint* val, bool)
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  if (reg->lz93d50 && !reg->has_wram && addr >= 0x6000 && addr <= 0x7FFF) {
    u8 data = 0; // todo: eeprom (use prg-ram memory?)
    u8 barcode = 0;
    if (reg->has_barcode) {
      // todo: second barcode eeprom
    }
    *val = (*val & 0xEF) | (data & 0x10) | (barcode & 0x08);
    return true;
  }
  return false;
}

static bool map_bandai_fcg_cpu_write(uint addr, uint val)
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  if (reg->lz93d50 ? (addr & 0x8000) : ((addr & 0xE000) == 0x6000)) {
    switch (addr & 0x000F) {
      case 0x00:
      case 0x01:
      case 0x02:
      case 0x03:
        if (reg->has_outer_prg) {
          reg->outer_page = ((val & 1) << 4);
          reg->prg_page = reg->outer_page | (reg->prg_page & 0x0F);
          map_bandai_fcg_update();
          return true;
        }
        if (reg->has_barcode) {
          // todo: barcode
          return true;
        }
      case 0x04:
      case 0x05:
      case 0x06:
      case 0x07:
        if (!reg->has_outer_prg && !reg->has_barcode) {
          reg->chr[addr & 7] = val;
          map_bandai_fcg_update();
        }
        return true;
      case 0x08:
        reg->prg_page = (reg->prg_page & 0xF0) | (val & 0x0F);
        map_bandai_fcg_update();
        return true;
      case 0x09:
        reg->mirror = (val & 3);
        map_bandai_fcg_update();
        return true;
      case 0x0A: {
        if (reg->lz93d50) {
          reg->irq_counter = reg->irq_latch;
        }
        reg->irq_enabled = (val & 0x01);
        map_irq(false);
        return true;
      }
      case 0x0B:
        reg->irq_latch = (reg->irq_latch & 0xFF00) | val;
        if (!reg->lz93d50) {
          reg->irq_counter = reg->irq_latch;
        }
        return true;
      case 0x0C:
        reg->irq_latch = (reg->irq_latch & 0x00FF) | (val << 8);
        if (!reg->lz93d50) {
          reg->irq_counter = reg->irq_latch;
        }
        return true;
      case 0x0D:
        if (reg->lz93d50) {
          if (reg->has_wram) {
            reg->prg_ram_enabled = (val & 0x20);
            map_bandai_fcg_update();
          }
          // else if (reg->has_barcode) {
          //  // todo: eeprom, barcode
          // } else {
          //  // todo: eeprom
          // }
        }
        return true;
    }
  }
  return false;
}

static void map_bandai_fcg_cpu_cyc()
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  if (reg->irq_enabled) {
    if (reg->irq_counter == 0) {
      map_irq(true);
    } else {
      --reg->irq_counter;
    }
  }
}

static void map_bandai_fcg_load_cb()
{
  map_set_cpu_read_cb(map_bandai_fcg_cpu_read);
  map_set_cpu_write_cb(map_bandai_fcg_cpu_write);
  map_set_cpu_cyc_cb(map_bandai_fcg_cpu_cyc);
  map_bandai_fcg_update();
}

static void map_bandai_fcg_load()
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  mn_rom rom = mn_rom_get();
  reg->lz93d50 = (rom->submapper == 5);
  map_bandai_fcg_load_cb();
}

static void map_bandai_fcg_wram_load()
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  reg->lz93d50 = true;
  reg->has_outer_prg = true;
  reg->has_wram = true;
  map_bandai_fcg_load_cb();
}

static void map_bandai_fcg_barcode_load()
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  reg->lz93d50 = true;
  reg->has_barcode = true;
  map_bandai_fcg_load_cb();
}

static void map_bandai_fcg_eeprom128_load()
{
  map_bandai_fcg* reg = (map_bandai_fcg*)map_reg();
  reg->lz93d50 = true;
  reg->has_eeprom128 = true;
  map_bandai_fcg_load_cb();
}

typedef struct
{
  uint irq_addr;
  u8 irq_filter;
  u8 irq_counter;
  u8 irq_latch;
  u8 irq_reload;
  u8 irq_mode;
  u8 irq_prescaler;
  u8 irq_enabled;
  u8 irq_delay;
  u8 chr0;
  u8 chr1;
  u8 chr2;
  u8 chr3;
  u8 chr4;
  u8 chr5;
  u8 prg0;
  u8 prg1;
  u8 chr6;
  u8 chr7;
  u8 prg2;
  u8 ctrl;
  u8 alt_mirror;
  u8 mirror_mode;
} map_tengen_rambo1;
static_assert(sizeof(map_tengen_rambo1) <= MAP_REG_SIZE);

static void map_tengen_rambo1_update()
{
  map_tengen_rambo1* reg = (map_tengen_rambo1*)map_reg();
  uint chr0 = reg->chr0;
  uint chr1 = reg->chr1;
  uint chr2 = reg->chr2;
  uint chr3 = reg->chr3;
  uint chr4 = reg->chr4;
  uint chr5 = reg->chr5;
  uint chr6 = reg->chr6;
  uint chr7 = reg->chr7;
  if (reg->alt_mirror) {
    chr0 &= 0x7F;
    chr1 &= 0x7F;
    chr2 &= 0x7F;
    chr3 &= 0x7F;
    chr4 &= 0x7F;
    chr5 &= 0x7F;
    chr6 &= 0x7F;
    chr7 &= 0x7F;
    if (reg->ctrl & 0x80) {
      map_ciram_page(reg->chr4 >> 7, 0x8);
      map_ciram_page(reg->chr5 >> 7, 0x9);
      map_ciram_page(reg->chr6 >> 7, 0xA);
      map_ciram_page(reg->chr7 >> 7, 0xB);
    } else {
      map_ciram_page(reg->chr0 >> 7, 0x8);
      map_ciram_page(reg->chr0 >> 7, 0x9);
      map_ciram_page(reg->chr2 >> 7, 0xA);
      map_ciram_page(reg->chr2 >> 7, 0xB);
    }
  }
  if (reg->ctrl & 0x80) {
    if (reg->ctrl & 0x20) {
      map_chr_page_1k(chr0, 4);
      map_chr_page_1k(chr1, 5);
      map_chr_page_1k(chr2, 6);
      map_chr_page_1k(chr3, 7);
    } else {
      map_chr_page_2k(chr0 >> 1, 2);
      map_chr_page_2k(chr2 >> 1, 3);
    }
    map_chr_page_1k(chr4, 0);
    map_chr_page_1k(chr5, 1);
    map_chr_page_1k(chr6, 2);
    map_chr_page_1k(chr7, 3);
  } else {
    if (reg->ctrl & 0x20) {
      map_chr_page_1k(chr0, 0);
      map_chr_page_1k(chr1, 1);
      map_chr_page_1k(chr2, 2);
      map_chr_page_1k(chr3, 3);
    } else {
      map_chr_page_2k(chr0 >> 1, 0);
      map_chr_page_2k(chr2 >> 1, 1);
    }
    map_chr_page_1k(chr4, 4);
    map_chr_page_1k(chr5, 5);
    map_chr_page_1k(chr6, 6);
    map_chr_page_1k(chr7, 7);
  }
  if (reg->ctrl & 0x40) {
    map_prg_rom_page_8k(reg->prg2, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
    map_prg_rom_page_8k(reg->prg0, 6);
    map_prg_rom_page_8k(-1, 7);
  } else {
    map_prg_rom_page_8k(reg->prg0, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
    map_prg_rom_page_8k(reg->prg2, 6);
    map_prg_rom_page_8k(-1, 7);
  }
  if (!mn_rom_get()->alt_mirror && !reg->alt_mirror) {
    if (reg->mirror_mode & 1) {
      map_ciram_horiz_mirror();
    } else {
      map_ciram_vert_mirror();
    }
  }
}

static bool map_tengen_rambo1_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_tengen_rambo1* reg = (map_tengen_rambo1*)map_reg();
  switch (addr & 0xE001) {
    case 0x8000:
      reg->ctrl = val;
      map_tengen_rambo1_update();
      break;
    case 0x8001:
      switch (reg->ctrl & 0x0F) {
        case 0x0: reg->chr0 = val; break;
        case 0x1: reg->chr2 = val; break;
        case 0x2: reg->chr4 = val; break;
        case 0x3: reg->chr5 = val; break;
        case 0x4: reg->chr6 = val; break;
        case 0x5: reg->chr7 = val; break;
        case 0x6: reg->prg0 = val; break;
        case 0x7: reg->prg1 = val; break;
        case 0x8: reg->chr1 = val; break;
        case 0x9: reg->chr3 = val; break;
        case 0xF: reg->prg2 = val; break;
      }
      map_tengen_rambo1_update();
      break;
    case 0xA000:
      reg->mirror_mode = val;
      map_tengen_rambo1_update();
      break;
    case 0xA001: break;
    case 0xC000: reg->irq_latch = val; break;
    case 0xC001:
      reg->irq_mode = (val & 1);
      reg->irq_prescaler = 0;
      reg->irq_reload = true;
      break;
    case 0xE000:
      reg->irq_enabled = false;
      map_irq(false);
      break;
    case 0xE001: reg->irq_enabled = true; break;
  }
  return true;
}

static void map_tengen_rambo1_irq_clock()
{
  map_tengen_rambo1* reg = (map_tengen_rambo1*)map_reg();
  if (reg->irq_counter == 0 || reg->irq_reload) {
    reg->irq_counter = reg->irq_latch;
    if (reg->irq_reload && reg->irq_latch != 0 && reg->irq_latch != 0xFF) {
      ++reg->irq_counter; // hw bug?
    }
  } else {
    --reg->irq_counter;
  }
  if (reg->irq_counter == 0 && reg->irq_enabled) {
    reg->irq_delay = 2;
  }
  reg->irq_reload = false;
}

static void map_tengen_rambo1_ppu_addr(uint addr)
{
  map_tengen_rambo1* reg = (map_tengen_rambo1*)map_reg();
  reg->irq_addr = addr;
}

static void map_tengen_rambo1_cpu_cyc()
{
  map_tengen_rambo1* reg = (map_tengen_rambo1*)map_reg();
  if (reg->irq_delay > 0) {
    if (--reg->irq_delay == 0) {
      map_irq(true);
    }
  }
  if (reg->irq_mode == 0) {
    if (reg->irq_addr & 0x1000) {
      if (reg->irq_filter == 0) {
        map_tengen_rambo1_irq_clock();
      }
      reg->irq_filter = 5;
    } else if (reg->irq_filter > 0) {
      --reg->irq_filter;
    }
  } else {
    if (++reg->irq_prescaler == 4) {
      reg->irq_prescaler = 0;
      map_tengen_rambo1_irq_clock();
    }
  }
}

static void map_tengen_rambo1_load()
{
  map_set_cpu_write_cb(map_tengen_rambo1_cpu_write);
  map_set_ppu_addr_cb(map_tengen_rambo1_ppu_addr);
  map_set_cpu_cyc_cb(map_tengen_rambo1_cpu_cyc);
  map_tengen_rambo1_update();
}

static void map_tengen_rambo1_800037_load()
{
  map_tengen_rambo1* reg = (map_tengen_rambo1*)map_reg();
  reg->alt_mirror = true;
  map_tengen_rambo1_load();
}

typedef struct
{
  u8 ctrl;
  u8 prg0;
  u8 prg1;
  u8 chr[8];
  u8 no_9000;
} map_irem_g101;
static_assert(sizeof(map_irem_g101) <= MAP_REG_SIZE);

static void map_irem_g101_update()
{
  map_irem_g101* reg = (map_irem_g101*)map_reg();
  if (reg->ctrl & 2) {
    map_prg_rom_page_8k(-2, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
    map_prg_rom_page_8k(reg->prg0, 6);
    map_prg_rom_page_8k(-1, 7);
  } else {
    map_prg_rom_page_8k(reg->prg0, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
    map_prg_rom_page_8k(-2, 6);
    map_prg_rom_page_8k(-1, 7);
  }
  map_chr_page_1k(reg->chr[0], 0);
  map_chr_page_1k(reg->chr[1], 1);
  map_chr_page_1k(reg->chr[2], 2);
  map_chr_page_1k(reg->chr[3], 3);
  map_chr_page_1k(reg->chr[4], 4);
  map_chr_page_1k(reg->chr[5], 5);
  map_chr_page_1k(reg->chr[6], 6);
  map_chr_page_1k(reg->chr[7], 7);
  if (reg->ctrl & 1) {
    map_ciram_horiz_mirror();
  } else {
    map_ciram_vert_mirror();
  }
}

static bool map_irem_g101_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_irem_g101* reg = (map_irem_g101*)map_reg();
  switch (addr & 0xF000) {
    case 0x8000:
      reg->prg0 = (val & 0x1F);
      map_irem_g101_update();
      break;
    case 0x9000:
      if (!reg->no_9000) {
        reg->ctrl = val;
        map_irem_g101_update();
      }
      break;
    case 0xA000:
      reg->prg1 = (val & 0x1F);
      map_irem_g101_update();
      break;
    case 0xB000:
      reg->chr[addr & 7] = val;
      map_irem_g101_update();
      break;
  }
  return true;
}

static void map_irem_g101_load()
{
  map_irem_g101* reg = (map_irem_g101*)map_reg();
  mn_rom rom = mn_rom_get();
  if (rom->submapper == 1) {
    reg->no_9000 = true;
    map_ciram_single_low();
  }
  map_set_cpu_write_cb(map_irem_g101_cpu_write);
  map_irem_g101_update();
}

typedef struct
{
  uint irq_latch;
  uint irq_counter;
  u8 irq_enabled;
  u8 ctrl;
  u8 prg0;
  u8 prg1;
  u8 chr[8];
  u8 mirror;
} map_irem_h3001;
static_assert(sizeof(map_irem_h3001) <= MAP_REG_SIZE);

static void map_irem_h3001_update()
{
  map_irem_h3001* reg = (map_irem_h3001*)map_reg();
  if (reg->ctrl & 2) {
    map_prg_rom_page_8k(-2, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
    map_prg_rom_page_8k(reg->prg0, 6);
    map_prg_rom_page_8k(-1, 7);
  } else {
    map_prg_rom_page_8k(reg->prg0, 4);
    map_prg_rom_page_8k(reg->prg1, 5);
    map_prg_rom_page_8k(-2, 6);
    map_prg_rom_page_8k(-1, 7);
  }
  map_chr_page_1k(reg->chr[0], 0);
  map_chr_page_1k(reg->chr[1], 1);
  map_chr_page_1k(reg->chr[2], 2);
  map_chr_page_1k(reg->chr[3], 3);
  map_chr_page_1k(reg->chr[4], 4);
  map_chr_page_1k(reg->chr[5], 5);
  map_chr_page_1k(reg->chr[6], 6);
  map_chr_page_1k(reg->chr[7], 7);
  switch (reg->mirror) {
    case 0: map_ciram_vert_mirror(); break;
    case 2: map_ciram_horiz_mirror(); break;
    case 1:
    case 3: map_ciram_single_low(); break;
  }
}

static bool map_irem_h3001_cpu_write(uint addr, uint val)
{
  if (addr < 0x8000) {
    return false;
  }
  map_irem_h3001* reg = (map_irem_h3001*)map_reg();
  switch (addr & 0xF000) {
    case 0x8000:
      reg->prg0 = (val & 0x1F);
      map_irem_h3001_update();
      break;
    case 0x9000:
      switch (addr & 7) {
        case 0:
          reg->ctrl = val;
          map_irem_h3001_update();
          break;
        case 1:
          reg->mirror = ((val >> 6) & 3);
          map_irem_h3001_update();
          break;
        case 3:
          reg->irq_enabled = (val >> 7);
          map_irq(false);
          break;
        case 4:
          reg->irq_counter = reg->irq_latch;
          map_irq(false);
          break;
        case 5: reg->irq_latch = (reg->irq_latch & 0x00FF) | (val << 8); break;
        case 6: reg->irq_latch = (reg->irq_latch & 0xFF00) | val; break;
      }
      break;
    case 0xA000:
      reg->prg1 = (val & 0x1F);
      map_irem_h3001_update();
      break;
    case 0xB000:
      reg->chr[addr & 7] = val;
      map_irem_h3001_update();
      break;
  }
  return true;
}

static void map_irem_h3001_cpu_cyc()
{
  map_irem_h3001* reg = (map_irem_h3001*)map_reg();
  if (reg->irq_enabled && reg->irq_counter > 0) {
    if (--reg->irq_counter == 0) {
      map_irq(true);
    }
  }
}

static void map_irem_h3001_load()
{
  map_set_cpu_write_cb(map_irem_h3001_cpu_write);
  map_set_cpu_cyc_cb(map_irem_h3001_cpu_cyc);
  map_irem_h3001_update();
}

bool map_other_load(bool init)
{
  mn_rom rom = mn_rom_get();
  switch (rom->mapper) {
    case 16: map_bandai_fcg_load(); break;
    case 18: map_jaleco_ss_load(); break;
    case 19: map_namco_163_load(); break;
    case 21:
    case 22:
    case 23:
    case 25:
    case 27: map_vrc2_vrc4_load(); break;
    case 24: map_vrc6a_load(); break;
    case 26: map_vrc6b_load(); break;
    case 28: map_action53_load(init); break;
    case 32: map_irem_g101_load(); break;
    case 33: map_taito_tc0190_load(); break;
    case 48: map_taito_tc0690_load(); break;
    case 64: map_tengen_rambo1_load(); break;
    case 65: map_irem_h3001_load(); break;
    case 67: map_sunsoft3_load(); break;
    case 68: map_sunsoft4_load(); break;
    case 69: map_sunsoft_fme7_load(); break;
    case 73: map_vrc3_load(); break;
    case 75: map_vrc1_load(); break;
    case 76: map_namco_3446_load(); break;
    case 80: map_taito_x1005_load(); break;
    case 82: map_taito_x1017_load(); break;
    case 85: map_vrc7_load(); break;
    case 88: map_namco_3433_load(); break;
    case 95: map_namco_3425_load(); break;
    case 153: map_bandai_fcg_wram_load(); break;
    case 154: map_namco_3453_load(); break;
    case 157: map_bandai_fcg_barcode_load(); break;
    case 158: map_tengen_rambo1_800037_load(); break;
    case 159: map_bandai_fcg_eeprom128_load(); break;
    case 206: map_namco_108_load(); break;
    case 207: map_taito_x1005a_load(); break;
    case 210: map_namco_175_340_load(); break;
    case 552: map_taito_x1017_load(); break;
    case 682: map_rainbow_load(init); break;
    default: return false;
  }
  return true;
}
