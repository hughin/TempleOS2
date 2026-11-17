// multiboot.h - Multiboot 1 header file (minimal)
#ifndef INCLUDE_MULTIBOOT_H
#define INCLUDE_MULTIBOOT_H

#include <stdint.h>

// The magic number passed in EAX by the bootloader
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

// Flag bits in multiboot_info_t.flags
#define MULTIBOOT_INFO_MEMORY    0x00000001
#define MULTIBOOT_INFO_BOOTDEV   0x00000002
#define MULTIBOOT_INFO_CMDLINE   0x00000004
#define MULTIBOOT_INFO_MODS      0x00000008
#define MULTIBOOT_INFO_AOUT_SYMS 0x00000010
#define MULTIBOOT_INFO_ELF_SHDR  0x00000020
#define MULTIBOOT_INFO_MEM_MAP   0x00000040
#define MULTIBOOT_INFO_DRIVE_INFO 0x00000080
#define MULTIBOOT_INFO_CONFIG_TABLE 0x00000100
#define MULTIBOOT_INFO_BOOT_LOADER_NAME 0x00000200
#define MULTIBOOT_INFO_APM_TABLE 0x00000400
#define MULTIBOOT_INFO_VBE_INFO  0x00000800

// The Multiboot information structure
typedef struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];        // union of a.out/ELF symbols, 16 bytes
    uint32_t mmap_length;    // size of the memory map buffer
    uint32_t mmap_addr;      // physical address of the memory map
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;
} __attribute__((packed)) multiboot_info_t;

// Each module has a start, end, and optional string 
typedef struct multiboot_mod_list {
    uint32_t mod_start;
    uint32_t mod_end;
    uint32_t cmdline;
    uint32_t pad;
} __attribute__((packed)) multiboot_mod_list_t;

/* One entry in the GRUB memory map.
 * addr and len are 64-bit per the Multiboot 1 specification.
 * size is the size of this entry minus the size field itself.
 */
typedef struct multiboot_memory_map {
    uint32_t size;
    uint64_t addr;
    uint64_t len;
    uint32_t type;
} __attribute__((packed)) multiboot_memory_map_t;

#endif