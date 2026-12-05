#include "fb.h"
#include "serial.h"
#include "log.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "multiboot.h"
#include "pfa.h"
#include "kheap.h"
#include "tss.h"
#include "fs.h"
#include "vfs.h"
#include "fs_kernel.h"
#include "process.h"
#include "timer.h"

#define MSG "Welcome to templeOS 2.0! courtsey of kmain.\n"
#define MSGSERIAL "Serial port ok!\n"

typedef void(*call_module_t)(void);

int kmain(unsigned int kernel_virtual_start_arg, unsigned int kernel_virtual_end_arg,
          unsigned int kernel_physical_start_arg, unsigned int kernel_physical_end_arg,
          unsigned int ebx){

    (void) kernel_virtual_start_arg;
    (void) kernel_virtual_end_arg;

    multiboot_info_t *mbinfo = (multiboot_info_t *) (ebx + 0xC0000000);
    serial_init(SERIAL_COM1_BASE);
    log_printf("kmain: higher half, serial up\n");

    pfa_init(mbinfo, kernel_physical_start_arg, kernel_physical_end_arg);
    log_printf("kmain: pfa_init done\n");

    // module checks 
    if (!(mbinfo->flags & MULTIBOOT_INFO_MODS)) {
        log_printf("ERROR: no modules loaded!\n");
        return 0xCAFEBABE;
    }
    if (mbinfo->mods_count != 1) {
        log_printf("ERROR: Expected 1 module, got %d\n", mbinfo->mods_count);
        return 0xCAFEBABE;
    }

    multiboot_mod_list_t *mods =
        (multiboot_mod_list_t *)(mbinfo->mods_addr + 0xC0000000);

    // reserve the module's frames BEFORE any pfa_alloc_page() 
    pfa_reserve(mods->mod_start, mods->mod_end);

    gdt_init();
    tss_init();
    kheap_init();
    idt_init();
    pic_remap();

    // file systems 
    if (fs_init((void *)(mods->mod_start + 0xC0000000)) != 0) {
        log_printf("ERROR: bad fs image\n");
        return 0xCAFEBABE;
    }
    initfs_init();          // mounts "/"    
    devfs_init();           // mounts "/dev" 
    ramfs_init();			// mounts "/tmp"

    // quick /dev/console test (write only, no interrupts needed) 
    struct vfs_node *con = vfs_lookup("/dev/console");
    if (con && con->ops && con->ops->write) {
        const char hello[] = "console via vfs ok\n";
        con->ops->write(con, 0, hello, sizeof hello - 1);
    }

    timer_init();
    pic_unmask_irq(0);     

    log_printf("free pages before processes: %d\n", (int)pfa_free_count());

    struct process *sh = process_create("/shell");
    if(!sh){
    	log_printf("ERROR: could not create shell\n");
    	return 0xDEADBEEF;
    }
    process_start(sh);

    return 0xCAFEBABE;
}


