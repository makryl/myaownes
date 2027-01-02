#pragma once


#include "map_internal.h"
#include "common.h"

typedef struct
{
  u8 prg_ctrl;
  u8 chr_ctrl;
  u8 bg_ext_hi;
  u8 sp_ext_hi;
  u8 fill_tile;
  u8 fill_attr;
  u8 win_ctrl;
  u8 win_page;
  u8 win_x_start;
  u8 win_x_stop;
  u8 win_y_start;
  u8 win_y_stop;
  u8 win_scroll_x;
  u8 win_scroll_y;
  u8 fpga_page;
  u16 fpga_addr;
  u8 fpga_inc;
  u8 vec_ctrl;
  u8 vec_nmi_hi;
  u8 vec_nmi_lo;
  u8 vec_irq_hi;
  u8 vec_irq_lo;
  u8 irq_ppu_enabled;
  u8 irq_ppu_pending;
  u8 irq_ppu_latch;
  u8 irq_ppu_offset;
  u8 irq_ppu_jitter;
  u8 irq_ppu_parity;
  u16 irq_ppu_last_addr;
  u8 irq_ppu_sl_counter;
  u8 irq_ppu_fetch_counter;
  u8 irq_ppu_in_frame;
  u8 irq_ppu_hblank;
  u8 irq_ppu_filter_on;
  u8 irq_ppu_filter_off;
  u16 irq_cpu_latch;
  u16 irq_cpu_counter;
  u8 irq_cpu_enabled;
  u8 irq_cpu_ack_periodic;
  u8 irq_cpu_ack_4011;
  u8 irq_cpu_pending;
  u8 irq_wifi_pending;
  u8 irq_status;
  u8 wifi_ctrl;
  u16 prg_page[10];
  u16 chr_page[16];
  u8 nt_ctrl[4];
  u8 nt_page[4];
  u8 sp_ext_lo[0x40];
  u8 sprite_size;
  u8 ext_bg_ctrl;
  u8 ext_bg_byte;
  u8 ext_sp_addr1;
  u8 ext_sp_addr2;
  u8 oam_slow_page;
  u8 oam_ext_page;
  u8 oam_limit;
  u8 oam_slow_lock;
  u8 oam_ext_proc;
  u8 oam_addr;
  u8 oam_y[0x40];
} map_rainbow;
static_assert(sizeof(map_rainbow) <= MAP_REG_SIZE);

static void map_rainbow_prg_8000_page(uint sp, uint dp, uint shift)
{
  bool is_ram = (sp & 0x8000);
  sp &= 0x07FF;
  if (is_ram) {
    map_prg_ram_page(sp, dp, shift, false);
  } else {
    map_prg_rom_page(sp, dp, shift);
  }
}

static void map_rainbow_prg_6000_page(uint sp, uint dp, uint shift)
{
  uint chip = (sp >> 14);
  sp &= 0x07FF;
  switch (chip) {
    case 0:
    case 1: map_prg_rom_page(sp, dp, shift); break;
    case 2: map_prg_ram_page(sp, dp, shift, false); break;
    case 3: map_cpu_exram_page(sp, dp, shift); break;
  }
}

static void map_rainbow_update_prg()
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  switch (reg->prg_ctrl & 7) {
    case 0: map_rainbow_prg_8000_page(reg->prg_page[2], 1, MAP_PAGE_32K); break;
    case 1:
      map_rainbow_prg_8000_page(reg->prg_page[2], 2, MAP_PAGE_16K);
      map_rainbow_prg_8000_page(reg->prg_page[6], 3, MAP_PAGE_16K);
      break;
    case 2:
      map_rainbow_prg_8000_page(reg->prg_page[2], 2, MAP_PAGE_16K);
      map_rainbow_prg_8000_page(reg->prg_page[6], 6, MAP_PAGE_8K);
      map_rainbow_prg_8000_page(reg->prg_page[8], 7, MAP_PAGE_8K);
      break;
    case 3:
      map_rainbow_prg_8000_page(reg->prg_page[2], 4, MAP_PAGE_8K);
      map_rainbow_prg_8000_page(reg->prg_page[4], 5, MAP_PAGE_8K);
      map_rainbow_prg_8000_page(reg->prg_page[6], 6, MAP_PAGE_8K);
      map_rainbow_prg_8000_page(reg->prg_page[8], 7, MAP_PAGE_8K);
      break;
    default:
      map_rainbow_prg_8000_page(reg->prg_page[2], 8, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[3], 9, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[4], 10, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[5], 11, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[6], 12, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[7], 13, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[8], 14, MAP_PAGE_4K);
      map_rainbow_prg_8000_page(reg->prg_page[9], 15, MAP_PAGE_4K);
      break;
  }

  if (reg->prg_ctrl & 0x80) {
    map_rainbow_prg_6000_page(reg->prg_page[0], 6, MAP_PAGE_4K);
    map_rainbow_prg_6000_page(reg->prg_page[1], 7, MAP_PAGE_4K);
  } else {
    map_rainbow_prg_6000_page(reg->prg_page[0], 3, MAP_PAGE_8K);
  }
}

static void map_rainbow_update_chr()
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  uint chip = (reg->chr_ctrl >> 6);
  switch (chip) {
    case 0:
    case 1: {
      uint mode = (reg->chr_ctrl & 7);
      uint shift = 0;
      switch (mode) {
        case 0: shift = MAP_PAGE_8K; break;
        case 1: shift = MAP_PAGE_4K; break;
        case 2: shift = MAP_PAGE_2K; break;
        case 3: shift = MAP_PAGE_1K; break;
        default: shift = MAP_PAGE_512; break;
      }
      uint pages = (1 << (MAP_PAGE_8K - shift));
      for (uint i = 0; i < pages; ++i) {
        if (chip) {
          map_chr_ram_page(reg->chr_page[i], i, shift);
        } else {
          map_chr_rom_page(reg->chr_page[i], i, shift);
        }
      }
      break;
    }
    case 2:
      map_ppu_exram_page(0, 0, MAP_PAGE_4K);
      map_ppu_exram_page(0, 1, MAP_PAGE_4K);
      break;
    case 3:
      for (uint i = 0; i < 4; ++i) {
        map_ppu_ciram_page(0, (i << 1) | 0);
        map_ppu_ciram_page(1, (i << 1) | 1);
      }
      break;
  }
}

static void map_rainbow_update_nt()
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  for (uint i = 0; i < 4; ++i) {
    uint ctrl = reg->nt_ctrl[i];
    uint sp = reg->nt_page[i];
    uint dp = 8 + i;
    switch (ctrl >> 6) {
      case 0: map_ciram_page(sp & 1, dp); break;
      case 1:
        map_chr_ram_page(sp, dp, MAP_PAGE_1K);
        map_chr_ram_page(sp, dp + 4, MAP_PAGE_1K);
        break;
      case 2:
        map_ppu_exram_page(sp & 3, dp, MAP_PAGE_1K);
        map_ppu_exram_page(sp & 3, dp + 4, MAP_PAGE_1K);
        break;
      case 3:
        map_chr_rom_page(sp, dp, MAP_PAGE_1K);
        map_chr_rom_page(sp, dp + 4, MAP_PAGE_1K);
        break;
    }
  }
}

static void map_rainbow_update_fpga()
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  map_cpu_exram_page(3, 9, MAP_PAGE_2K);
  map_cpu_exram_page(reg->fpga_page, 5, MAP_PAGE_4K);
}

static void map_rainbow_update_irq()
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  reg->irq_status = ((reg->irq_ppu_enabled && reg->irq_ppu_pending) << 7)
                  | ((reg->irq_cpu_enabled && reg->irq_cpu_pending) << 6) | reg->irq_wifi_pending;
  map_irq(reg->irq_status);
}

static void map_rainbow_reset()
{
  map_rainbow* reg = (map_rainbow*)map_reg();

  reg->prg_ctrl = 0;
  reg->prg_page[2] = 0;

  reg->chr_ctrl = 0;
  reg->chr_page[0] = 0;

  reg->nt_page[0] = 0;
  reg->nt_page[1] = 0;
  reg->nt_page[2] = 1;
  reg->nt_page[3] = 1;
  reg->nt_ctrl[0] = 0;
  reg->nt_ctrl[1] = 0;
  reg->nt_ctrl[2] = 0;
  reg->nt_ctrl[3] = 0;

  reg->win_page = 0;
  reg->win_ctrl = 0x80;

  reg->oam_slow_page = 7;
  reg->oam_ext_page = 6;
  reg->oam_slow_lock = false;
  reg->oam_ext_proc = false;

  reg->irq_ppu_enabled = false;
  reg->irq_ppu_pending = false;
  reg->irq_ppu_offset = 135;

  reg->irq_cpu_enabled = false;
  reg->irq_cpu_pending = false;
  reg->irq_cpu_ack_periodic = false;
  reg->irq_cpu_ack_4011 = false;

  reg->vec_ctrl = 0;
  reg->wifi_ctrl = 0;

  // todo: $41A9	$00	Disable EXP6/EXP9 outputs and disable IPCM (Increment PCM)
  // todo: $41AA	$0F	Set default master volume

  map_rainbow_update_prg();
  map_rainbow_update_chr();
  map_rainbow_update_nt();
  map_rainbow_update_fpga();
}

static void map_rainbow_read_ext(uint page, uint addr, uint* val, uint shift)
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  mn_rom rom = mn_rom_get();
  uint ext_addr = (page << shift) | (addr & ((1 << shift) - 1));
  uint chip = (reg->chr_ctrl >> 6);
  const u8* mem = nullptr;
  uint size = 0;
  switch (chip) {
    case 0:
      mem = rom->chr_rom;
      size = rom->chr_rom_size;
      break;
    case 1:
      mem = rom->chr_ram;
      size = rom->chr_ram_size;
      break;
    case 2:
      mem = map_exram();
      size = 0x1000;
      break;
    case 3:
      mem = map_ciram();
      size = 0x800;
      break;
  }
  ext_addr &= size - 1;
  if (mem && ext_addr < size) {
    *val = mem[ext_addr];
  }
}

static bool map_rainbow_cpu_write(uint addr, uint val)
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  if (addr >= 0x4200 && addr <= 0x423F) {
    reg->sp_ext_lo[addr - 0x4200] = val;
    return true;
  }
  switch (addr) {
    case 0x401C:
    case 0x401D:
    case 0x401E:
    case 0x401F:
      // todo: EPSM
      return true;
    case 0x4100:
      reg->prg_ctrl = val;
      map_rainbow_update_prg();
      return true;
    case 0x4106:
    case 0x4107:
    case 0x4108:
    case 0x4109:
    case 0x410A:
    case 0x410B:
    case 0x410C:
    case 0x410D:
    case 0x410E:
    case 0x410F:
      reg->prg_page[addr - 0x4106] = (reg->prg_page[addr - 0x4106] & 0x00FF) | (val << 8);
      map_rainbow_update_prg();
      return true;
    case 0x4115:
      reg->fpga_page = (val & 1);
      map_rainbow_update_fpga();
      return true;
    case 0x4116:
    case 0x4117:
    case 0x4118:
    case 0x4119:
    case 0x411A:
    case 0x411B:
    case 0x411C:
    case 0x411D:
    case 0x411E:
    case 0x411F:
      reg->prg_page[addr - 0x4116] = (reg->prg_page[addr - 0x4116] & 0xFF00) | val;
      map_rainbow_update_prg();
      return true;
    case 0x4120:
      reg->chr_ctrl = val;
      map_rainbow_update_chr();
      return true;
    case 0x4121: reg->bg_ext_hi = (val & 0x1F); return true;
    case 0x4124: reg->fill_tile = val; return true;
    case 0x4125: reg->fill_attr = (val & 3); return true;
    case 0x4126:
    case 0x4127:
    case 0x4128:
    case 0x4129:
      reg->nt_page[addr - 0x4126] = val;
      map_rainbow_update_nt();
      return true;
    case 0x412A:
    case 0x412B:
    case 0x412C:
    case 0x412D:
      reg->nt_ctrl[addr - 0x412A] = val;
      map_rainbow_update_nt();
      return true;
    case 0x412E: reg->win_page = (val & 3); return true;
    case 0x412F: reg->win_ctrl = val; return true;
    case 0x4130:
    case 0x4131:
    case 0x4132:
    case 0x4133:
    case 0x4134:
    case 0x4135:
    case 0x4136:
    case 0x4137:
    case 0x4138:
    case 0x4139:
    case 0x413A:
    case 0x413B:
    case 0x413C:
    case 0x413D:
    case 0x413E:
    case 0x413F:
      reg->chr_page[addr - 0x4130] = (reg->chr_page[addr - 0x4130] & 0x00FF) | ((val & 0x3F) << 8);
      map_rainbow_update_chr();
      return true;
    case 0x4140:
    case 0x4141:
    case 0x4142:
    case 0x4143:
    case 0x4144:
    case 0x4145:
    case 0x4146:
    case 0x4147:
    case 0x4148:
    case 0x4149:
    case 0x414A:
    case 0x414B:
    case 0x414C:
    case 0x414D:
    case 0x414E:
    case 0x414F:
      reg->chr_page[addr - 0x4140] = (reg->chr_page[addr - 0x4140] & 0xFF00) | val;
      map_rainbow_update_chr();
      return true;
    case 0x4150: reg->irq_ppu_latch = val; return true;
    case 0x4151:
      reg->irq_ppu_enabled = true;
      map_rainbow_update_irq();
      return true;
    case 0x4152:
      reg->irq_ppu_enabled = false;
      reg->irq_ppu_pending = false;
      map_rainbow_update_irq();
      return true;
    case 0x4153: reg->irq_ppu_offset = val < 1 ? 1 : val > 170 ? 170 : val; return true;
    case 0x4157: reg->irq_ppu_parity = 0; return true; // todo: =1 in mesen?
    case 0x4158: reg->irq_cpu_latch = (reg->irq_cpu_latch & 0x00FF) | (val << 8); return true;
    case 0x4159: reg->irq_cpu_latch = (reg->irq_cpu_latch & 0xFF00) | val; return true;
    case 0x415A:
      reg->irq_cpu_pending = false;
      reg->irq_cpu_enabled = (val & 1);
      reg->irq_cpu_ack_periodic = (val & 2);
      reg->irq_cpu_ack_4011 = (val & 4);
      if (reg->irq_cpu_enabled) {
        reg->irq_cpu_counter = reg->irq_cpu_latch;
      }
      map_rainbow_update_irq();
      return true;
    case 0x415B:
      reg->irq_cpu_pending = false;
      reg->irq_cpu_enabled = reg->irq_cpu_ack_periodic;
      map_rainbow_update_irq();
      return true;
    case 0x415C: reg->fpga_addr = (reg->fpga_addr & 0x00FF) | ((val & 0x1F) << 8); return true;
    case 0x415D: reg->fpga_addr = (reg->fpga_addr & 0xFF00) | val; return true;
    case 0x415E: reg->fpga_inc = val; return true;
    case 0x415F:
      map_exram()[reg->fpga_addr & 0x1FFF] = val;
      reg->fpga_addr += reg->fpga_inc;
      return true;
    case 0x416B: reg->vec_ctrl = (val & 3); return true;
    case 0x416C: reg->vec_nmi_hi = val; return true;
    case 0x416D: reg->vec_nmi_lo = val; return true;
    case 0x416E: reg->vec_irq_hi = val; return true;
    case 0x416F: reg->vec_irq_lo = val; return true;
    case 0x4170: reg->win_x_start = (val & 0x1F); return true;
    case 0x4171: reg->win_x_stop = (val & 0x1F); return true;
    case 0x4172: reg->win_y_start = val; return true;
    case 0x4173: reg->win_y_stop = val; return true;
    case 0x4174: reg->win_scroll_x = (val & 0x1F); return true;
    case 0x4175: reg->win_scroll_y = val > 239 ? 239 : val; return true;
    case 0x4190: reg->wifi_ctrl = (val & 3); return true;
    case 0x4191:
    case 0x4192:
    case 0x4193:
    case 0x4194:
      // todo: wi-fi
      return true;
    case 0x41A0:
    case 0x41A1:
    case 0x41A2:
    case 0x41A3:
    case 0x41A4:
    case 0x41A5:
    case 0x41A6:
    case 0x41A7:
    case 0x41A8:
    case 0x41A9:
    case 0x41AA:
    case 0x41AB:
    case 0x41AC:
    case 0x41AD:
    case 0x41AE:
    case 0x41AF:
      // todo: audio
      return true;
    case 0x4240: reg->sp_ext_hi = (val & 7); return true;
    case 0x4241: reg->oam_slow_page = (val & 7); return true;
    case 0x4242: reg->oam_ext_page = (val & 7); return true;
    case 0x4243: reg->oam_limit = (val & 0x3F); return true;
  }
  return false;
}

static bool map_rainbow_cpu_read(uint addr, uint* val, bool trace)
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  switch (addr) {
    case 0x4100: *val = reg->prg_ctrl; return true;
    case 0x4120: *val = reg->chr_ctrl; return true;
    case 0x4150: *val = reg->irq_ppu_sl_counter; return true;
    case 0x4151:
      *val = (reg->irq_ppu_hblank << 7) | (reg->irq_ppu_in_frame << 6);
      if (!trace) {
        reg->irq_ppu_pending = false;
        map_rainbow_update_irq();
      }
      return true;
    case 0x4154: *val = reg->irq_ppu_jitter; return true;
    case 0x4157: *val = reg->irq_ppu_parity; return true;
    case 0x415F:
      *val = map_exram()[reg->fpga_addr & 0x1FFF];
      if (!trace) {
        reg->fpga_addr += reg->fpga_inc;
      }
      return true;
    case 0x4160: {
#ifdef __EMSCRIPTEN__
      uint platform = 2;
#else
      uint platform = 1;
#endif
      uint version = 1;
      *val = (platform << 5) | version;
      return true;
    }
    case 0x4161: *val = reg->irq_status; return true;
    case 0x4190: *val = reg->wifi_ctrl; return true;
    case 0x4191: *val = 0; return true; // todo: wifi rx ready/ack
    case 0x4192: *val = 0x80; return true; // todo: wifi tx sent/send
    case 0x4280:
      if (!trace) {
        reg->oam_slow_lock = true;
        reg->oam_ext_proc = false;
      }
      break;
    case 0x4282:
      if (!trace) {
        if (reg->oam_slow_lock) {
          reg->oam_slow_lock = false;
        } else {
          reg->oam_ext_proc = true;
        }
      }
      break;
    case 0xFFFA:
      if (reg->vec_ctrl & 1) {
        *val = reg->vec_nmi_lo;
        return true;
      }
      return false;
    case 0xFFFB:
      if (reg->vec_ctrl & 1) {
        *val = reg->vec_nmi_hi;
        return true;
      }
      return false;
    case 0xFFFC:
    case 0xFFFD:
      if (!trace) {
        map_rainbow_reset();
      }
      return false;
    case 0xFFFE:
      if (reg->vec_ctrl & 2) {
        *val = reg->vec_irq_lo;
        return true;
      }
      return false;
    case 0xFFFF:
      if (reg->vec_ctrl & 2) {
        *val = reg->vec_irq_hi;
        return true;
      }
      return false;
  }
  if (!reg->oam_ext_proc) {
    if (addr >= 0x4280 && addr <= 0x47FF) {
      uint p = addr - 0x4280;
      uint i = p / 5;
      uint end = (reg->oam_limit + 1) * 4;
      if (i < end) {
        switch (p % 5) {
          case 0: *val = 0xA9; break; // LDA #XX
          case 1: *val = map_cpu_read_raw(0x4800 + (reg->oam_slow_page << 8) + i, *val); break;
          case 2: *val = 0x8D; break; // STA $2004
          case 3: *val = 0x04; break;
          case 4: *val = 0x20; break;
        }
        return true;
      } else if (i == end) {
        *val = 0x60; // RTS
        return true;
      }
    }
  } else {
    if (addr >= 0x4282 && addr <= 0x47FF) {
      uint p = addr - 0x4282;
      uint i = p / 5;
      uint end = reg->oam_limit + 1;
      if (i < end) {
        switch (p % 5) {
          case 0: *val = 0xA9; break; // LDA #XX
          case 1: *val = map_cpu_read_raw(0x4800 + (reg->oam_ext_page << 8) + i * 4, *val); break;
          case 2: *val = 0x8D; break; // STA $42XX
          case 3: *val = i; break;
          case 4: *val = 0x42; break;
        }
        return true;
      } else if (i == end) {
        *val = 0x60; // RTS
        return true;
      }
    }
  }
  return false;
}

static bool map_rainbow_ppu_read(uint addr, uint* val)
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  reg->irq_ppu_filter_off = 0;
  ++reg->irq_ppu_fetch_counter;
  bool is_2XXX = (addr & 0x3000) == 0x2000;
  if (is_2XXX && addr == reg->irq_ppu_last_addr) {
    if (++reg->irq_ppu_filter_on == 2) {
      reg->irq_ppu_hblank = false;
      reg->irq_ppu_fetch_counter = 0;
      reg->ext_sp_addr1 = 0xFF;
      reg->ext_sp_addr2 = 0xFF;
      if (reg->irq_ppu_in_frame) {
        ++reg->irq_ppu_sl_counter;
      } else {
        reg->irq_ppu_in_frame = true;
        reg->irq_ppu_sl_counter = 0;
      }
    }
  } else {
    reg->irq_ppu_filter_on = 0;
  }
  reg->irq_ppu_last_addr = addr;
  if (!reg->irq_ppu_in_frame) {
    return false;
  }
  if (reg->irq_ppu_fetch_counter == 128) {
    reg->irq_ppu_hblank = true;
  }
  if (reg->irq_ppu_sl_counter == reg->irq_ppu_latch && reg->irq_ppu_fetch_counter == reg->irq_ppu_offset) {
    reg->irq_ppu_pending = true;
    map_rainbow_update_irq();
  }
  bool is_bg = (reg->irq_ppu_fetch_counter < 128 || reg->irq_ppu_fetch_counter >= 160);
  if (is_bg) {
    bool is_win = false;
    uint win_x = 0;
    uint win_y = 0;
    if (reg->chr_ctrl & 0x10) {
      uint bg_y = (reg->irq_ppu_fetch_counter < 128) ? reg->irq_ppu_sl_counter : reg->irq_ppu_sl_counter + 1;
      uint bg_x = (reg->irq_ppu_fetch_counter < 128) ? (reg->irq_ppu_fetch_counter >> 2) + 2
                : (reg->irq_ppu_fetch_counter < 168) ? ((reg->irq_ppu_fetch_counter - 160) >> 2)
                                                     : -1;
      bool in_y = reg->win_y_start <= reg->win_y_stop ? bg_y >= reg->win_y_start && bg_y <= reg->win_y_stop
                                                      : bg_y >= reg->win_y_start || bg_y <= reg->win_y_stop;
      bool in_x = reg->win_x_start <= reg->win_x_stop ? bg_x >= reg->win_x_start && bg_x <= reg->win_x_stop
                                                      : bg_x >= reg->win_x_start || bg_x <= reg->win_x_stop;
      if (in_y && in_x) {
        is_win = true;
        win_x = (bg_x + reg->win_scroll_x) & 0x1F;
        win_y = (bg_y + reg->win_scroll_y) % 240;
      }
    }
    if (is_2XXX) {
      uint ext_addr = (addr & 0x3FF);
      if (ext_addr < 0x3C0) {
        uint nt_page = ((addr >> 10) & 3);
        reg->ext_bg_ctrl = is_win ? reg->win_ctrl : reg->nt_ctrl[nt_page];
        if (reg->ext_bg_ctrl & 0x20) {
          *val = reg->fill_tile;
          return true;
        }
        uint nt_addr = is_win ? (((win_y >> 3) << 5) | win_x) : ext_addr;
        if (reg->ext_bg_ctrl & 3) {
          uint ext_page = ((reg->ext_bg_ctrl >> 2) & 3);
          reg->ext_bg_byte = map_exram()[(ext_page << 10) | nt_addr];
        }
        if (is_win) {
          *val = map_exram()[(reg->win_page << 10) | nt_addr];
          return true;
        }
      } else {
        if (reg->ext_bg_ctrl & 0x20) {
          *val = reg->fill_attr * 0x55;
          return true;
        }
        if (reg->ext_bg_ctrl & 1) {
          uint ext_attr = (reg->ext_bg_byte >> 6);
          *val = ext_attr * 0x55;
          return true;
        }
        if (is_win) {
          uint at_addr = 0x3C0 | ((win_y >> 5) << 3) | (win_x >> 2);
          uint attr = map_exram()[(reg->win_page << 10) | at_addr];
          uint shift = ((win_y & 0x10) >> 2) | (win_x & 2);
          *val = ((attr >> shift) & 3) * 0x55;
          return true;
        }
      }
    } else if (addr < 0x2000) {
      uint chr_addr = is_win ? ((addr & ~7) | (win_y & 7)) : addr;
      if (reg->ext_bg_ctrl & 2) {
        uint ext_page = (reg->bg_ext_hi << 6) | (reg->ext_bg_byte & 0x3F);
        map_rainbow_read_ext(ext_page, chr_addr, val, MAP_PAGE_4K);
        return true;
      }
      if (is_win) {
        *val = map_ppu_read_raw(chr_addr, *val);
        return true;
      }
    }
  } else { // sprites
    if (addr < 0x2000 && (reg->chr_ctrl & 0x20)) {
      uint addr2 = (reg->irq_ppu_fetch_counter - 128) >> 2;
      uint height = reg->sprite_size ? 16 : 8;
      while (reg->ext_sp_addr2 != addr2 && reg->ext_sp_addr1 != 63) {
        uint y = reg->oam_y[++reg->ext_sp_addr1];
        if (reg->irq_ppu_sl_counter >= y && reg->irq_ppu_sl_counter < y + height) {
          ++reg->ext_sp_addr2;
        }
      }
      if (reg->ext_sp_addr2 == addr2) {
        uint ext_page = (reg->sp_ext_hi << 8) | reg->sp_ext_lo[reg->ext_sp_addr1];
        map_rainbow_read_ext(ext_page, addr, val, reg->sprite_size ? MAP_PAGE_8K : MAP_PAGE_4K);
        return true;
      }
    }
  }
  return false;
}

static void map_rainbow_cpu_cyc()
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  if (++reg->irq_ppu_filter_off == 3) {
    reg->irq_ppu_filter_on = 0;
    reg->irq_ppu_in_frame = false;
    reg->irq_ppu_hblank = false;
    reg->irq_ppu_pending = false;
    reg->irq_ppu_sl_counter = 0xFF;
    map_rainbow_update_irq();
  }
  reg->irq_ppu_jitter = reg->irq_ppu_pending ? reg->irq_ppu_jitter + 1 : 0;
  reg->irq_ppu_parity ^= 0x80;

  if (reg->irq_cpu_enabled && reg->irq_cpu_counter) {
    if (--reg->irq_cpu_counter == 0) {
      reg->irq_cpu_pending = true;
      reg->irq_cpu_counter = reg->irq_cpu_latch;
      map_rainbow_update_irq();
    }
  }
}

static void map_rainbow_cpu_internal(uint addr, uint val)
{
  map_rainbow* reg = (map_rainbow*)map_reg();
  switch (addr) {
    case 0x2000: reg->sprite_size = (val & 0x20); break;
    case 0x2003: reg->oam_addr = val; break;
    case 0x2004:
      if ((reg->oam_addr & 0x03) == 0) {
        reg->oam_y[reg->oam_addr >> 2] = val;
      }
      ++reg->oam_addr;
      break;
    case 0x4011:
      if (reg->irq_cpu_ack_4011) {
        reg->irq_cpu_pending = false;
        reg->irq_cpu_enabled = reg->irq_cpu_ack_periodic;
        map_rainbow_update_irq();
      }
      break;
  }
}

void map_rainbow_load(bool init)
{
  map_exram_size(0x2000);

  map_set_cpu_cyc_cb(map_rainbow_cpu_cyc);
  map_set_cpu_read_cb(map_rainbow_cpu_read);
  map_set_cpu_write_cb(map_rainbow_cpu_write);
  map_set_cpu_internal_cb(map_rainbow_cpu_internal);
  map_set_ppu_read_cb(map_rainbow_ppu_read);

  if (init) {
    map_rainbow_reset();
  } else {
    map_rainbow_update_prg();
    map_rainbow_update_chr();
    map_rainbow_update_nt();
    map_rainbow_update_fpga();
  }
}
