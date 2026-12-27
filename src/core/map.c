#include "map.h"
#include "cpu.h"
#include "dev.h"
#include "common.h"
#include "map_internal.h"
#include "map_discrete.h"
#include "map_mmc.h"
#include "map_other.h"

static struct
{
  const u8* cpu_read_page[0x10000 >> MAP_PAGE_CPU_SHIFT];
  u8* cpu_write_page[0x10000 >> MAP_PAGE_CPU_SHIFT];
  const u8* ppu_read_page[0x4000 >> MAP_PAGE_PPU_SHIFT];
  u8* ppu_write_page[0x4000 >> MAP_PAGE_PPU_SHIFT];

  map_cpu_cyc_cb cpu_cyc;
  map_cpu_read_cb cpu_read;
  map_cpu_write_cb cpu_write;
  map_cpu_internal_cb cpu_internal;
  map_ppu_addr_cb ppu_addr;
  map_ppu_read_cb ppu_read;
  map_ppu_write_cb ppu_write;

  mn_rom rom;
} map_dyn;

static struct
{
  bool apu_irq: 1;
  bool irq: 1;
  uint exram_size;
  MN_CACHE_LINE u8 reg[MAP_REG_SIZE];
  MN_CACHE_LINE u8 ciram[0x1000];
  MN_CACHE_LINE u8 exram[0x2000];
} map;

void map_set_cpu_cyc_cb(map_cpu_cyc_cb cb) { map_dyn.cpu_cyc = cb; }
void map_set_cpu_read_cb(map_cpu_read_cb cb) { map_dyn.cpu_read = cb; }
void map_set_cpu_write_cb(map_cpu_write_cb cb) { map_dyn.cpu_write = cb; }
void map_set_cpu_internal_cb(map_cpu_internal_cb cb) { map_dyn.cpu_internal = cb; }
void map_set_ppu_addr_cb(map_ppu_addr_cb cb) { map_dyn.ppu_addr = cb; }
void map_set_ppu_read_cb(map_ppu_read_cb cb) { map_dyn.ppu_read = cb; }
void map_set_ppu_write_cb(map_ppu_write_cb cb) { map_dyn.ppu_write = cb; }

void* map_reg() { return map.reg; }
u8* map_ciram() { return map.ciram; }
u8* map_exram() { return map.exram; }
uint map_reg_read(uint idx) { return ((uint*)map.reg)[idx]; }
void map_reg_write(uint idx, uint val) { ((uint*)map.reg)[idx] = val; }
mn_rom mn_rom_get() { return map_dyn.rom; }
uint map_size() { return sizeof(map) - sizeof(map.exram) + map.exram_size; }
void* map_data() { return &map; }
bool map_ready() { return map_dyn.rom && !map_dyn.rom->mapper_error; }
void map_cpu_irq() { cpu_irq(map.apu_irq || map.irq); }
void map_exram_size(uint size) { map.exram_size = size; }

void map_irq(bool enabled)
{
  if (map.irq != enabled) {
    map.irq = enabled;
    map_cpu_irq();
  }
}

void map_apu_irq(bool enabled)
{
  if (map.apu_irq != enabled) {
    map.apu_irq = enabled;
    map_cpu_irq();
  }
}

void map_cpu_cyc()
{
  if (map_dyn.cpu_cyc) {
    map_dyn.cpu_cyc();
  }
}


uint map_cpu_read_raw(uint addr, uint val)
{
  const u8* page = map_dyn.cpu_read_page[addr >> MAP_PAGE_CPU_SHIFT];
  if (page) {
    val = page[addr & MAP_PAGE_CPU_MASK];
  }
  return val;
}

void map_cpu_write_raw(uint addr, uint val)
{
  u8* page = map_dyn.cpu_write_page[addr >> MAP_PAGE_CPU_SHIFT];
  if (page) {
    page[addr & MAP_PAGE_CPU_MASK] = val;
  }
}

uint map_ppu_read_raw(uint addr, uint val)
{
  const u8* page = map_dyn.ppu_read_page[addr >> MAP_PAGE_PPU_SHIFT];
  if (page) {
    val = page[addr & MAP_PAGE_PPU_MASK];
  }
  return val;
}

void map_ppu_write_raw(uint addr, uint val)
{
  u8* page = map_dyn.ppu_write_page[addr >> MAP_PAGE_PPU_SHIFT];
  if (page) {
    page[addr & MAP_PAGE_PPU_MASK] = val;
  }
}

uint map_cpu_read(uint addr, uint val, bool trace)
{
  if (!map_dyn.cpu_read || !map_dyn.cpu_read(addr, &val, trace)) {
    val = map_cpu_read_raw(addr, val);
  }
  return val;
}

void map_cpu_write(uint addr, uint val)
{
  if (!map_dyn.cpu_write || !map_dyn.cpu_write(addr, val)) {
    map_cpu_write_raw(addr, val);
  }
}

void map_cpu_internal(uint addr, uint val)
{
  if (map_dyn.cpu_internal) {
    map_dyn.cpu_internal(addr, val);
  }
}

void map_ppu_addr(uint addr)
{
  if (map_dyn.ppu_addr) {
    map_dyn.ppu_addr(addr);
  }
}

uint map_ppu_read(uint addr, uint val)
{
  if (!map_dyn.ppu_read || !map_dyn.ppu_read(addr, &val)) {
    val = map_ppu_read_raw(addr, val);
  }
  return val;
}

void map_ppu_write(uint addr, uint val)
{
  if (!map_dyn.ppu_write || !map_dyn.ppu_write(addr, val)) {
    map_ppu_write_raw(addr, val);
  }
}

void map_clear_pages()
{
  memset((void*)map_dyn.cpu_read_page, 0, sizeof(map_dyn.cpu_read_page));
  memset((void*)map_dyn.cpu_write_page, 0, sizeof(map_dyn.cpu_write_page));
  memset((void*)map_dyn.ppu_read_page, 0, sizeof(map_dyn.ppu_read_page));
  memset((void*)map_dyn.ppu_write_page, 0, sizeof(map_dyn.ppu_write_page));
}

static uint map_page_mask(uint n)
{
  --n;
  n |= n >> 1;
  n |= n >> 2;
  n |= n >> 4;
  n |= n >> 8;
  n |= n >> 16;
  return n;
}

static uint map_page_clamp(uint page, uint size, uint shift)
{
  uint pages = (size >> shift);
  if (pages == 0) {
    // __builtin_debugtrap();
    return 0;
  }
  page &= map_page_mask(pages);
  if (page >= pages) {
    page %= pages;
  }
  return page;
}

static const u8* map_cpu_read_page(const u8* src, uint src_size, uint src_page, uint dst_page, uint shift)
{
  uint pages = (1 << (shift - MAP_PAGE_CPU_SHIFT));
  const u8* next = nullptr;
  for (uint i = 0; i < pages; ++i) {
    uint sp = map_page_clamp(src_page * pages + i, src_size, MAP_PAGE_CPU_SHIFT);
    next = src ? src + (sp << MAP_PAGE_CPU_SHIFT) : nullptr;
    map_dyn.cpu_read_page[dst_page * pages + i] = next;
  }
  return next;
}

static u8* map_cpu_write_page(u8* src, uint src_size, uint src_page, uint dst_page, uint shift)
{
  uint pages = (1 << (shift - MAP_PAGE_CPU_SHIFT));
  u8* next = nullptr;
  for (uint i = 0; i < pages; ++i) {
    uint sp = map_page_clamp(src_page * pages + i, src_size, MAP_PAGE_CPU_SHIFT);
    next = src ? src + (sp << MAP_PAGE_CPU_SHIFT) : nullptr;
    map_dyn.cpu_write_page[dst_page * pages + i] = next;
  }
  return next;
}

static const u8* map_ppu_read_page(const u8* src, uint src_size, uint src_page, uint dst_page, uint shift)
{
  uint pages = (1 << (shift - MAP_PAGE_PPU_SHIFT));
  const u8* next = nullptr;
  for (uint i = 0; i < pages; ++i) {
    uint sp = map_page_clamp(src_page * pages + i, src_size, MAP_PAGE_PPU_SHIFT);
    next = src ? src + (sp << MAP_PAGE_PPU_SHIFT) : nullptr;
    map_dyn.ppu_read_page[dst_page * pages + i] = next;
  }
  return next;
}

static u8* map_ppu_write_page(u8* src, uint src_size, uint src_page, uint dst_page, uint shift)
{
  uint pages = (1 << (shift - MAP_PAGE_PPU_SHIFT));
  u8* next = nullptr;
  for (uint i = 0; i < pages; ++i) {
    uint sp = map_page_clamp(src_page * pages + i, src_size, MAP_PAGE_PPU_SHIFT);
    next = src ? src + (sp << MAP_PAGE_PPU_SHIFT) : nullptr;
    map_dyn.ppu_write_page[dst_page * pages + i] = next;
  }
  return next;
}

void map_prg_clear_page(uint dp, uint shift)
{
  map_cpu_read_page(nullptr, 0, 0, dp, shift);
  map_cpu_write_page(nullptr, 0, 0, dp, shift);
}

void map_prg_rom_page(uint sp, uint dp, uint shift)
{
  map_cpu_read_page(map_dyn.rom->prg_rom, map_dyn.rom->prg_rom_size, sp, dp, shift);
  map_cpu_write_page(nullptr, 0, 0, dp, shift);
}

void map_prg_ram_page(uint sp, uint dp, uint shift, bool readonly)
{
  if (map_dyn.rom->prg_ram_size < MAP_PAGE_CPU_SIZE) {
    // probably eeprom
  } else {
    map_cpu_read_page(map_dyn.rom->prg_ram, map_dyn.rom->prg_ram_size, sp, dp, shift);
    map_cpu_write_page(readonly ? nullptr : map_dyn.rom->prg_ram, map_dyn.rom->prg_ram_size, sp, dp, shift);
  }
}

void map_chr_rom_page(uint sp, uint dp, uint shift)
{
  map_ppu_read_page(map_dyn.rom->chr_rom, map_dyn.rom->chr_rom_size, sp, dp, shift);
  map_ppu_write_page(nullptr, 0, 0, dp, shift);
}

void map_chr_ram_page(uint sp, uint dp, uint shift)
{
  map_ppu_read_page(map_dyn.rom->chr_ram, map_dyn.rom->chr_ram_size, sp, dp, shift);
  map_ppu_write_page(map_dyn.rom->chr_ram, map_dyn.rom->chr_ram_size, sp, dp, shift);
}

void map_chr_page(uint sp, uint dp, uint shift)
{
  uint rom_pages = (map_dyn.rom->chr_rom_size >> shift);
  if (sp < rom_pages || map_dyn.rom->chr_ram_size == 0) {
    map_chr_rom_page(sp, dp, shift);
  } else {
    sp -= rom_pages;
    map_chr_ram_page(sp, dp, shift);
  }
}

void map_prg_clear_page_1k(uint dp) { map_prg_clear_page(dp, MAP_PAGE_1K); }
void map_prg_clear_page_2k(uint dp) { map_prg_clear_page(dp, MAP_PAGE_2K); }
void map_prg_clear_page_4k(uint dp) { map_prg_clear_page(dp, MAP_PAGE_4K); }
void map_prg_clear_page_8k(uint dp) { map_prg_clear_page(dp, MAP_PAGE_8K); }
void map_prg_clear_page_16k(uint dp) { map_prg_clear_page(dp, MAP_PAGE_16K); }
void map_prg_clear_page_32k(uint dp) { map_prg_clear_page(dp, MAP_PAGE_32K); }

void map_prg_rom_page_1k(uint sp, uint dp) { map_prg_rom_page(sp, dp, MAP_PAGE_1K); };
void map_prg_rom_page_2k(uint sp, uint dp) { map_prg_rom_page(sp, dp, MAP_PAGE_2K); };
void map_prg_rom_page_4k(uint sp, uint dp) { map_prg_rom_page(sp, dp, MAP_PAGE_4K); };
void map_prg_rom_page_8k(uint sp, uint dp) { map_prg_rom_page(sp, dp, MAP_PAGE_8K); };
void map_prg_rom_page_16k(uint sp, uint dp) { map_prg_rom_page(sp, dp, MAP_PAGE_16K); };
void map_prg_rom_page_32k(uint sp, uint dp) { map_prg_rom_page(sp, dp, MAP_PAGE_32K); };

void map_prg_ram_page_1k(uint sp, uint dp, bool readonly) { map_prg_ram_page(sp, dp, MAP_PAGE_1K, readonly); };
void map_prg_ram_page_2k(uint sp, uint dp, bool readonly) { map_prg_ram_page(sp, dp, MAP_PAGE_2K, readonly); };
void map_prg_ram_page_4k(uint sp, uint dp, bool readonly) { map_prg_ram_page(sp, dp, MAP_PAGE_4K, readonly); };
void map_prg_ram_page_8k(uint sp, uint dp, bool readonly) { map_prg_ram_page(sp, dp, MAP_PAGE_8K, readonly); };

void map_chr_page_512(uint sp, uint dp) { map_chr_page(sp, dp, MAP_PAGE_512); }
void map_chr_page_1k(uint sp, uint dp) { map_chr_page(sp, dp, MAP_PAGE_1K); }
void map_chr_page_2k(uint sp, uint dp) { map_chr_page(sp, dp, MAP_PAGE_2K); }
void map_chr_page_4k(uint sp, uint dp) { map_chr_page(sp, dp, MAP_PAGE_4K); }
void map_chr_page_8k(uint sp, uint dp) { map_chr_page(sp, dp, MAP_PAGE_8K); }

void map_cpu_exram_page(uint sp, uint dp, uint shift)
{
  map_cpu_read_page(map.exram, map.exram_size, sp, dp, shift);
  map_cpu_write_page(map.exram, map.exram_size, sp, dp, shift);
}

void map_ppu_exram_page(uint sp, uint dp, uint shift)
{
  map_ppu_read_page(map.exram, map.exram_size, sp, dp, shift);
  map_ppu_write_page(map.exram, map.exram_size, sp, dp, shift);
}

void map_nt_page(uint sp, uint dp, bool use_chr)
{
  if (use_chr) {
    map_chr_page_1k(sp, dp);
    map_chr_page_1k(sp, dp + 4);
  } else {
    map_ciram_page(sp, dp);
  }
}

void map_cpu_ciram_page(uint sp, uint dp, bool readonly)
{
  map_cpu_read_page(map.ciram, sizeof(map.ciram), sp, dp, MAP_PAGE_1K);
  map_cpu_write_page(readonly ? nullptr : map.ciram, sizeof(map.ciram), sp, dp, MAP_PAGE_1K);
}

void map_ppu_ciram_page(uint sp, uint dp)
{
  map_ppu_read_page(map.ciram, sizeof(map.ciram), sp, dp, MAP_PAGE_1K);
  map_ppu_write_page(map.ciram, sizeof(map.ciram), sp, dp, MAP_PAGE_1K);
}

void map_ciram_page(uint sp, uint dp)
{
  map_ppu_ciram_page(sp, dp);
  map_ppu_ciram_page(sp, dp + 4);
}

void map_ciram_single_low()
{
  map_ciram_page(0, 0x8);
  map_ciram_page(0, 0x9);
  map_ciram_page(0, 0xA);
  map_ciram_page(0, 0xB);
}

void map_ciram_single_high()
{
  map_ciram_page(1, 0x8);
  map_ciram_page(1, 0x9);
  map_ciram_page(1, 0xA);
  map_ciram_page(1, 0xB);
}

void map_ciram_vert_mirror()
{
  map_ciram_page(0, 0x8);
  map_ciram_page(1, 0x9);
  map_ciram_page(0, 0xA);
  map_ciram_page(1, 0xB);
}

void map_ciram_horiz_mirror()
{
  map_ciram_page(0, 0x8);
  map_ciram_page(0, 0x9);
  map_ciram_page(1, 0xA);
  map_ciram_page(1, 0xB);
}

void map_ciram_four_screen()
{
  map_ciram_page(0, 0x8);
  map_ciram_page(1, 0x9);
  map_ciram_page(2, 0xA);
  map_ciram_page(3, 0xB);
}

static void map_nrom_load()
{
  map_prg_rom_page_16k(0, 2);
  map_prg_rom_page_16k(-1, 3);
  map_prg_ram_page_8k(0, 3, false);
  map_chr_page_8k(0, 0);

  if (map_dyn.rom->alt_mirror) {
    map_ciram_four_screen();
  } else if (map_dyn.rom->vert_mirror) {
    map_ciram_vert_mirror();
  } else {
    map_ciram_horiz_mirror();
  }
}

bool map_rom_load(mn_rom rom, bool init)
{
  memset(&map_dyn, 0, sizeof(map_dyn));
  map_dyn.rom = rom;
  rom->mapper_error = false;
  dev_region_update();
  map_nrom_load();

  if (rom->mapper == 0) {
    return true;
  }

  if (map_discrete_load(init)) {
    return true;
  }

  if (map_mmc_load(init)) {
    return true;
  }

  if (map_other_load(init)) {
    return true;
  }

  rom->mapper_error = true;
  return false;
}

bool mn_rom_set(mn_rom rom)
{
  memset(&map_dyn, 0, sizeof(map_dyn));
  memset(&map, 0, sizeof(map));
  if (rom) {
    if (!map_rom_load(rom, true)) {
      return false;
    }
    mn_power();
  }
  return true;
}
