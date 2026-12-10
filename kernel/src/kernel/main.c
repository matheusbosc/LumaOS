/**
 * @file main.c
 * @brief Main File for the experimental kernel & OS
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 *
 * @todo Move tests to a separate file/group all tests together.
 */

#include <stddef.h>
#include <stdbool.h>

#include <drivers/serial.h>
#include <drivers/console.h>
#include <drivers/keyboard.h>

#include <arch/x86_64/idt.h>
#include <arch/x86_64/gdt.h>
#include <arch/x86_64/irq.h>
#include <arch/x86_64/pic.h>
#include <arch/x86_64/pit.h>
#include <arch/x86_64/paging.h>

#include <lib/kstring.h>
#include <lib/parser.h>

#include <limine/limine.h>

#include <kernel/tests.h>
#include <kernel/panic.h>
#include <kernel/assert.h>
#include <kernel/hexdump.h>
#include <kernel/kprintf.h>
#include <kernel/vars.h>
#include <kernel/log.h>

#include <mm/pmm.h>
#include <mm/heap.h>
#include <mm/vmm.h>

#include <arch/x86_64/apic.h>
#include <kernel/task.h>
#include <kernel/sched.h>
#include <lib/xoshiro256.h>

// Prototypes
static void hcf(void);
static bool output_init(void);
static void interrupt_system_init(void);
static void memory_init(void);
static void gdt_idt_init(void);
static void thread_test(void *arg);
static void thread_test2(void *arg);
static void thread_test3(void *arg);

extern int font_type;

static bool use_apic = true;

extern struct console main_console;  // The main console info

// LIMINE
__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

// REQUEST START

__attribute__((used, section(".limine_requests")))
static volatile struct limine_bootloader_info_request bootloader_info_request = {
    .id = LIMINE_BOOTLOADER_INFO_REQUEST_ID,
    .revision = 0

    //  RESPONSE FIELDS
    //  name, version (0-terminated strings)
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_firmware_type_request firmware_type_request = {
    .id = LIMINE_FIRMWARE_TYPE_REQUEST_ID,
    .revision = 0

    //  RESPONSE FIELDS
    //  firmware_type: LIMINE_FIRMWARE_TYPE_X86BIOS (0), LIMINE_FIRMWARE_TYPE_EFI32 (1), LIMINE_FIRMWARE_TYPE_EFI64 (2)
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0

    //  RESPONSE FIELDS
    //  offset
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0

    //  RESPONSE FIELDS
    //  entry_count, and entries: an array of pointers to structs with base, length, type
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_executable_address_request executable_address_request = {
    .id = LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID,
    .revision = 0

    //  RESPONSE FIELDS
    //  physical_base, virtual_base
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0

    //  RESPONSE FIELDS
    //  framebuffer_count, and framebuffers: an array of pointers to structs with address, width,
    //  height, pitch, bpp, memory_model, and the color mask sizes and shifts
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_executable_cmdline_request cmdline_request = {
    .id = LIMINE_EXECUTABLE_CMDLINE_REQUEST_ID,
    .revision = 0
};

// REQUEST END

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

/**
 * The main function called on OS boot
 */
void kmain(void) {

    // check if the base revision is supported
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        hcf();
    }

    // Initialization
    output_init();                  // Initialize output systems
    gdt_idt_init();                 // Initialize GDT and IDT
    memory_init();                  // Initialize memory systems
    interrupt_system_init();        // Initialize interrupt system
    task_init();

    // Thread Testing:

    {
        // #1

        LOG_INFO("Thread Test 1\n");

        uint64_t results[3];

        uint64_t end_time = timer_ticks + (timer_hz * 3);

        results[0] = end_time;
        results[1] = end_time;
        results[2] = end_time;

        struct task *a = thread_create("Task A", thread_test, &results[0], true);
        struct task *b = thread_create("Task B", thread_test, &results[1], true);
        struct task *c = thread_create("Task C", thread_test, &results[2], true);

        while (a->state != TASK_DEAD &&
               b->state != TASK_DEAD &&
               c->state != TASK_DEAD)
        {
            thread_yield();
        }

        uint64_t max = results[0];
        uint64_t min = results[0];
        uint64_t average = 0;

        for (int i = 0; i < 3; i++)
        {
            if (results[i] > max) max = results[i];
            if (results[i] < min) min = results[i];
            average += results[i];
        }

        average /= 3;

        uint64_t spread = (max - min) * 10000 / average;
        uint64_t whole_num = spread / 100;
        uint64_t decimal_num = spread % 100;

        kprintf("Total Spread = %lu.%lu%%\n", whole_num, decimal_num);
        kprintf("Task A Count: %lu\n", results[0]);
        kprintf("Task B Count: %lu\n", results[1]);
        kprintf("Task C Count: %lu\n", results[2]);

        thread_join(a);
        thread_join(b);
        thread_join(c);
    }

    {
        // #2

        LOG_INFO("Thread Test 2\n");

        struct task *a = thread_create("Test 2 Task A", thread_test2, NULL, true);

        while (a->state != TASK_DEAD)
        {
            thread_yield();
        }

        thread_join(a);
    }

    {
        // #3

        LOG_INFO("Thread Test 3\n");

        heap_stats();

        struct task *a = thread_create("Test 3 Task A", thread_test3, NULL, true);
        struct task *b = thread_create("Test 3 Task B", thread_test3, NULL, true);

        while (a->state != TASK_DEAD &&
               b->state != TASK_DEAD)
        {
            thread_yield();
        }

        thread_join(a);
        thread_join(b);

        heap_stats();
    }

    // Initialization successful
    LOG_INFO("LumaOS Initialization Complete!\nPress any key to continue...");
    kbd_getchar();

    hcf(); // Halt
}

static void thread_test(void *arg)
{
    kprintf("Thread %s started\n", current->name);

    uint64_t end_time = *(uint64_t *)arg;

    *(uint64_t *)arg = 0;

    while (timer_ticks < end_time)
    {
        *(uint64_t *)arg += 1;
    }

    kprintf("Thread %s finished\n", current->name);
}

static void thread_test3(void *arg)
{
    kprintf("Thread %s started\n", current->name);

    for (int i = 0; i < 1000; i++)
    {
        void *alloc = kmalloc(16);
        kfree(alloc);
    }

    kprintf("Thread %s finished\n", current->name);
}

static void thread_test2(void *arg)
{
    kprintf("Thread %s started\n", current->name);

    uint64_t end_time = timer_ticks + (timer_hz * 3);

    uint64_t largest_lateness = 0;
    uint64_t lowest_lateness = UINT64_MAX;

    uint64_t run_count = 0;

    while (timer_ticks < end_time)
    {
        thread_sleep(100);

        uint64_t ticks = timer_ticks;
        uint64_t wake_tick = current->wake_tick;

        if (largest_lateness < ticks - wake_tick)
            largest_lateness = ticks - wake_tick;

        if (lowest_lateness > ticks - wake_tick)
            lowest_lateness = ticks - wake_tick;

        run_count++;
    }

    kprintf("Latency: %ld --> %ld  (%ld)\n", lowest_lateness, largest_lateness, run_count);

    kprintf("Thread %s finished\n", current->name);
}

/**
 * Halts the CPU, outputs the uptime, and outputs the user input to the console
 */
static void hcf(void) {
    if (main_console.cursor_row == main_console.rows - 1 && main_console.cursor_row != 0) {
        scroll_up();
        main_console.cursor_row--;
    }

    uint8_t current_row = main_console.cursor_row;
    uint8_t current_col = main_console.cursor_col;

    // Set cursor position
    main_console.cursor_row = main_console.rows - 1;
    main_console.cursor_col = 0;

    uint64_t previous_second = 0;

    previous_second = timer_ticks / timer_hz;
    // Print uptime
    uint64_t flags = irq_save(); // Save IRQ
    kprintf("Uptime %lds\r", previous_second); // Print

    irq_restore(flags); // Restore IRQ


    for (;;) {
        asm ("hlt");  // Halt the cpu


        int raw;
        while ((raw = kbd_buf_pop()) >= 0) {
            main_console.cursor_row = current_row;
            main_console.cursor_col = current_col;

            // Print character
            struct key_event ev;
            bool decode = kbd_decode((uint8_t)raw, &ev);
            if (decode && ev.pressed && ev.ascii && ctrl_down) {
                if (ev.ascii == 'L' || ev.ascii == 'l')
                {
                    console_clear();

                    main_console.cursor_row = main_console.rows - 1;
                    main_console.cursor_col = 0;

                    previous_second = timer_ticks / timer_hz;

                    // Print uptime
                    uint64_t flags = irq_save(); // Save IRQ
                    kprintf("Uptime %lds\r", previous_second); // Print


                    irq_restore(flags); // Restore IRQ

                    main_console.cursor_col = 0;
                    main_console.cursor_row = 0;
                }
                else if ((ev.ascii >= 'a' && ev.ascii <= 'z'))
                    kprintf("ctrl+%c (%u)", ev.ascii, ev.ascii - 'a' + 1);
                else if ((ev.ascii >= 'A' && ev.ascii <= 'Z'))
                    kprintf("ctrl+%c (%d)", ev.ascii, ev.ascii - 'A' + 1);

            } else if (decode && ev.pressed && ev.ascii){
                console_putc(ev.ascii);
                serial_putc(ev.ascii);
                if (ev.ascii == '\b') { // If its a backspace, erase the previous character as well
                    console_putc(' ');
                    console_putc('\b');

                }
            }

            // If the cursor is on the last row...
            if (main_console.cursor_row == main_console.rows - 1) {
                scroll_up();

                // Set the cursor to the second last row
                main_console.cursor_row -= 1;

                // Erase the second last row
                for (int i = 0; i < main_console.cols - 1; i++) {
                    console_putc(' ');
                }

                // Go back to the start of the row
                main_console.cursor_col = 0;

                // Make sure the uptime is still there correctly
                current_row = main_console.cursor_row;
                current_col = main_console.cursor_col;

                main_console.cursor_row = main_console.rows - 1;
                main_console.cursor_col = 0;

                previous_second = timer_ticks / timer_hz;

                // Print uptime
                uint64_t flags = irq_save(); // Save IRQ
                kprintf("Uptime %lds\r", previous_second); // Print


                irq_restore(flags); // Restore IRQ
            } else {
                // Reset the cursor for the uptime counter
                current_row = main_console.cursor_row;
                current_col = main_console.cursor_col;

                main_console.cursor_row = main_console.rows - 1;
                main_console.cursor_col = 0;
            }

            
        }

        if (timer_ticks / timer_hz != previous_second)
        {
            previous_second = timer_ticks / timer_hz;
            // Print uptime
            uint64_t flags = irq_save(); // Save IRQ
            kprintf("Uptime %lds\r", previous_second); // Print

            irq_restore(flags); // Restore IRQ
        }
    }
}

/**
 * Initialize the output systems (serial and framebuffer console) and parse any flags
 * @return Was the initialization successful
 */
static bool output_init(void)
{
    int serial_init_return = serial_init(); // Initialize the serial

    bool serial_success = serial_init_return == 0;

    // Get and assign the framebuffer
    if (framebuffer_request.response != NULL) {
        struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];

        if (fb == NULL) {
            kprintf("\n");
            if (get_debug_on()) LOG_ERROR("Framebuffer is NULL!\n");
            hcf();
        }

        main_console.fb = fb;  // Assign reference to framebuffer in the main console
    } else {
        kprintf("\n");
        if (get_debug_on()) LOG_ERROR("Framebuffer is NULL!\n");
        hcf();
    }

    // Check Font header magic number to see what font type it is
    if (*_binary_font_psf_start == 0x36 &&
        *(_binary_font_psf_start + 1) == 0x04) {
        font_type = FONT_PSF1;

    } else if (*_binary_font_psf_start == 0x72 &&
               *(_binary_font_psf_start + 1) == 0xB5 &&
               *(_binary_font_psf_start + 2) == 0x4A &&
               *(_binary_font_psf_start + 3) == 0x86) {
        font_type = FONT_PSF2;
    } else {
        kprintf("\n");
        LOG_ERROR("Font magic number does not match PSF1 or PSF2!\n");
        hcf(); // If the fonts magic number doesnt match psf1 or psf2, halt
    }

    // Get flags and apply them
    if (cmdline_request.response != NULL) {
        const char *cmdline = cmdline_request.response->cmdline; // Get the flags from the limine request

        // Set Logging Level
        char log_level[6] = {0};

        if (parse_string("log_level", cmdline, log_level, sizeof(log_level)))
        {
            if (strcmp(log_level, "error") == 0 || strcmp(log_level, "0") == 0)
                LOGGING_LEVEL = LOG_LEVEL_ERROR;

            else if (strcmp(log_level, "warn") == 0 || strcmp(log_level, "1") == 0)
                LOGGING_LEVEL = LOG_LEVEL_WARN;

            else if (strcmp(log_level, "info") == 0 || strcmp(log_level, "2") == 0)
                LOGGING_LEVEL = LOG_LEVEL_INFO;

            else if (strcmp(log_level, "debug") == 0 || strcmp(log_level, "3") == 0)
            {
                LOGGING_LEVEL = LOG_LEVEL_DEBUG;
                set_debug_on(true);
            }
        }

        // Enable Debugging
        set_debug_on(parse_bool("debug", cmdline)); // If the debug flag is set or equal to true, toggle debug logs on

        if (parse_flag("int.use_apic", cmdline))
            use_apic = parse_bool("int.use_apic", cmdline); // Enable or disable the APIC

    }

    LOG_INFO("Limine Request Section.................");

    console_init(); // Initialize console
    console_clear(); // Clear console

    LOG_INFO("Initializing Serial Output.............");

    if (serial_success) // Check if the serial initialization succeded
        kprintf("\033[92mPASS\n");
    else
        kprintf("\033[91mFAILED\n");

    LOG_INFO("Initializing Console...................\033[92mPASS\n");

    if (bootloader_info_request.response != NULL) {
        char *name = bootloader_info_request.response->name;
        char *version = bootloader_info_request.response->version;

        LOG_INFO("BOOTLOADER INFO:\n");
        LOG_INFO("Name: %s\n", name);
        LOG_INFO("Version: %s\n", version);
    }

    return serial_success && get_console_status();
}

/**
 * Initialize the interrupt system
 */
static void interrupt_system_init(void)
{
    LOG_INFO("Initializing IRQ and PIC Handlers......");
    if (get_debug_on()) kprintf("\n");

    // Remap the PIC vectors
    pic_remap(0x20, 0x28); // Initialize PIC

    // Initialize devices (PIC)
    pit_init(100); // Initialize timer
    keyboard_init();

    // Initialize devices (APIC)
    if (use_apic) init_apic(100);

    // Enable interrupts
    asm volatile ("sti"); // Re-enable interrupts

    kprintf("\033[92mPASS\n");
}

/**
 * Initialize the memory systems (Physical Memory Manager, Virtual Memory Manager, etc.)
 */
static void memory_init(void)
{
    // ------ Limine Requests - HHDM & Memory Map ------
    LOG_INFO("Getting Base Memory Data...............");

    if (hhdm_request.response != NULL) {
        uint64_t offset = hhdm_request.response->offset;
        set_hddm_offset(offset);
        LOG_DEBUG("HHDM Offset: %16lx\n\n", offset);
    } else
    {
        kprintf("\033[91mFAIL\n");
        LOG_ERROR("HHDM REQUEST is NULL\n");
        hcf();
    }

    if (memmap_request.response == NULL) {
        kprintf("\033[91mFAIL\n");
        LOG_ERROR("MEMMAP REQUEST is NULL\n");
        hcf();
    }

    kprintf("\033[92mPASS\n");

    // ------ Physical Memory Manager ------
    LOG_INFO("Initializing Physical Memory Manager...");

    // Initializing Physical Memory Manager
    pmm_init(memmap_request.response);
    
    kprintf("\033[92mPASS\n");

    // ------ Virtual Memory Manager ------
    LOG_INFO("Initializing Virtual Memory Manager....");

    vmm_init();
    vmm_add_region(0xFFFFC00000000000, 0xFFFFC00000000000 + 0x10000, PTE_WRITABLE); // Add a region for the kernel

    kprintf("\033[92mPASS\n");

    // ------ Heap Memory Manager ------
    LOG_INFO("Initializing Heap Memory Manager.......");

    heap_init();

    kprintf("\033[92mPASS\n");
}

/**
 * Initialize and test the GDT & IST
 */
static void gdt_idt_init(void)
{
    LOG_INFO("Initializing GDT & IST.................");

    init_gdt();
    init_idt();

    kprintf("\033[92mPASS\n");
}