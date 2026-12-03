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

#include "lib/xoshiro256.h"

// Prototypes
static void hcf(void);
static void draw_pixel(struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint8_t red, uint8_t green, uint8_t blue);
static void limine_request_verification(void);
static bool output_init(void);
static void interrupt_system_init(void);
static void memory_init(void);
static void gdt_idt_init(void);
static void kernel_self_tests(void);

extern int font_type;

static bool out_of_memory_test_1 = false;
static bool out_of_memory_test_2 = false;
static bool double_free_test = false;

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

    output_init();                  // Initialize output systems

    // Tests
    limine_request_verification();  // Output all limine requests for manual verification
    kernel_self_tests();            // Run kernel self tests

    // Inits
    gdt_idt_init();                 // Initialize GDT and IDT
    memory_init();                  // Initialize memory systems
    interrupt_system_init();        // Initialize interrupt system

    // Initialization successful
    LOG_INFO("LumaOS Initialization Complete!\nPress any key to continue...");
    kbd_getchar();

    hcf(); // Halt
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

    previous_second = pit_ticks / pit_frequency;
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
                if ((ev.ascii >= 'a' && ev.ascii <= 'z'))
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

                previous_second = pit_ticks / pit_frequency;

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

        if (pit_ticks / pit_frequency != previous_second)
        {
            previous_second = pit_ticks / pit_frequency;
            // Print uptime
            uint64_t flags = irq_save(); // Save IRQ
            kprintf("Uptime %lds\r", previous_second); // Print
            irq_restore(flags); // Restore IRQ
        }
    }
}

/**
 * Draws a pixel to the screen
 * @param fb Reference to the framebuffer
 * @param x The x pixel coordinate starting at 0
 * @param y The y pixel coordinate starting at 0
 * @param red Amount of red in the pixel (0-255)
 * @param green Amount of green in the pixel (0-255)
 * @param blue Amount of blue in the pixel (0-255)
 */
static void draw_pixel(struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint8_t red, uint8_t green, uint8_t blue) {
    if (x >= fb->width || y >= fb->height) { // Return if its outside the bounds of the screen
        return;
    }

    uint32_t *pixel_addr = (uint32_t *)(  // Get the address of the pixel
        (uint8_t *)fb->address + (y * fb->pitch) + (x * 4)
    );

    uint32_t pixel =  // Store the pixel as one int
        ((uint32_t)red   << fb->red_mask_shift) |
        ((uint32_t)green << fb->green_mask_shift) |
        ((uint32_t)blue  << fb->blue_mask_shift);

    *pixel_addr = pixel; // Set the value at the pixel address to the pixel int
}

/**
 * Output the limine request responses
 */
static void limine_request_verification(void)
{
    LOG_INFO("Limine Request Section.................");

    uint64_t width = main_console.fb->width;
    uint64_t height = main_console.fb->height;
    uint64_t pitch = main_console.fb->pitch;
    uint64_t bpp = main_console.fb->bpp;

    if (get_debug_on()) kprintf("\n\n");
    LOG_DEBUG("Framebuffer width: %d\n", width);
    LOG_DEBUG("Framebuffer height: %d\n", height);
    LOG_DEBUG("Framebuffer pitch: %d\n", pitch);
    LOG_DEBUG("Framebuffer bytes per pixel: %d\n\n", bpp);


    if (firmware_type_request.response != NULL) {
        uint64_t type = firmware_type_request.response->firmware_type;
        char *type_text;

        if (type == LIMINE_FIRMWARE_TYPE_X86BIOS) {
            type_text = "x86 BIOS";
        } else if (type == LIMINE_FIRMWARE_TYPE_EFI64) {
            type_text = "64-bit UEFI";
        } else if (type == LIMINE_FIRMWARE_TYPE_EFI32) {
            type_text = "32-bit UEFI";
        } else {
            type_text = "Unknown";
        }

        LOG_DEBUG("Firmware Type: %s\n\n", type_text);
    }

    if (hhdm_request.response != NULL) {
        uint64_t offset = hhdm_request.response->offset;

        set_hddm_offset(offset);

        LOG_DEBUG("HHDM Offset: %16lx\n\n", offset);
    } else
    {
        LOG_ERROR("HHDM REQUEST is NULL\n");
        hcf();
    }

    if (executable_address_request.response != NULL) {
        uint64_t virt = executable_address_request.response->virtual_base;
        uint64_t phys = executable_address_request.response->physical_base;

        LOG_DEBUG("Executable Virtual Address Base: %16lx\n", virt);
        LOG_DEBUG("Executable Physical Address Base: %16lx\n\n", phys);
    }

    if (memmap_request.response != NULL) {
        uint64_t entry_count = memmap_request.response->entry_count;

        LOG_DEBUG("MEMMAP:\n");

        for (unsigned int i = 0; i < entry_count; i++) {
            uint64_t base = (*memmap_request.response->entries[i]).base;
            uint64_t length = (*memmap_request.response->entries[i]).length;
            uint64_t type = (*memmap_request.response->entries[i]).type;

            LOG_DEBUG("Memmap entry %d:\n", i);
            LOG_DEBUG("  Base: %lx\n", base);
            LOG_DEBUG("  Length: %ld\n", length);

            char *type_str;

            switch (type) {
                case LIMINE_MEMMAP_USABLE:
                    type_str = "Usable";
                    break;
                case LIMINE_MEMMAP_RESERVED:
                    type_str = "Reserved";
                    break;
                case LIMINE_MEMMAP_ACPI_RECLAIMABLE:
                    type_str = "ACPI Reclaimable";
                    break;
                case LIMINE_MEMMAP_ACPI_NVS:
                    type_str = "ACPI NVS";
                    break;
                case LIMINE_MEMMAP_BAD_MEMORY:
                    type_str = "Bad Memory";
                    break;
                case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE:
                    type_str = "Bootloader Reclaimable";
                    break;
                case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES:
                    type_str = "Executable & Modules";
                    break;
                case LIMINE_MEMMAP_FRAMEBUFFER:
                    type_str = "Framebuffer";
                    break;
                case LIMINE_MEMMAP_RESERVED_MAPPED:
                    type_str = "Reserved (Mapped)";
                    break;
                default:
                    type_str = "Unknown";
                    break;
            }

            LOG_DEBUG("  Type: %s\n", type_str);
        }

        if (get_debug_on()) kprintf("\n");

    } else
    {
        LOG_ERROR("MEMMAP REQUEST is NULL\n");
        hcf();
    }

    kprintf("\033[94mCOMPLETE\n");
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

        // Special Tests
        double_free_test = parse_bool("mem.double_free_test", cmdline);
        out_of_memory_test_1 = parse_bool("mem.oom_test_1", cmdline);
        out_of_memory_test_2 = parse_bool("mem.oom_test_2", cmdline);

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

    // Disable APIC
    uint64_t apic_base = rdmsr(0x1B);

    if (apic_base & (1ULL << 10)) {
        apic_base &= ~(1ULL << 10);
        wrmsr(0x1B, apic_base);
    }

    apic_base &= ~(1ULL << 11);
    wrmsr(0x1B, apic_base);

    // Remap the PIC vectors
    pic_remap(0x20, 0x28); // Initialize PIC

    // Initialize devices
    pit_init(100); // Initialize timer
    keyboard_init();

    // Enable interrupts
    asm volatile ("sti"); // Re-enable interrupts

    kprintf("\033[92mPASS\n");
}

/**
 * Initialize the memory systems (Physical Memory Manager, Virtual Memory Manager, etc) and test them
 */
static void memory_init(void)
{
    LOG_INFO("Initializing Physical Memory Manager...");

    // Initializing Physical Memory Manager
    pmm_init(memmap_request.response);
    
    kprintf("\033[92mPASS\n");

    LOG_INFO("Initializing Virtual Memory Manager...");


    vmm_init();
    vmm_add_region(0xFFFFC00000000000, 0xFFFFC00000000000 + 0x10000, PTE_WRITABLE); // Add a region for the kernel

    kprintf("\033[92mPASS\n");

    LOG_INFO("Initializing Heap Memory Manager...");


    heap_init();

    kprintf("\033[92mPASS\n");



    // Run PMM tests
    if (get_debug_on())
    {
        LOG_DEBUG("PMM Tests\n");

        if (out_of_memory_test_1)
        {
            LOG_DEBUG("Out of Memory Test...\n");
            for (;;)
            {
                uint64_t addr = pmm_alloc_frame();
                uint64_t free_frames = get_pmm_state().free_frames;

                LOG_DEBUG("addr: %016lx   free frames: %lu\r", addr, free_frames);

                if (addr == 0)
                {
                    kprintf("\nOut of memory!\n");
                    if (get_pmm_state().free_frames == 0)
                    {
                        kprintf("\n");
                        LOG_DEBUG("Out of memory test successful! Reboot with flag \"mem.oom_test_1\" set to false to continue boot regularly.\n");
                    } else
                    {
                        kprintf("\n");
                        LOG_ERROR("Out of memory test failed! Free frames != 0. Reboot with flag \"mem.oom_test_1\" set to false to continue boot regularly.\n");
                    }
                    for (;;) asm volatile("hlt");
                }

            }
        }

        // Count Restore:
        LOG_DEBUG("Test 1 & 2: Count Restore & Uniqueness & Alignment\n");

        uint64_t free_frames_before = get_pmm_state().free_frames, free_frames_after;

        // Allocate Frames
        uint64_t frames[1000];
        for (int i = 0; i < 1000; i++)
        {
            frames[i] = pmm_alloc_frame();
        }

        // Verify frames are aligned, above 1MiB, and unique
        for (int i = 0; i < 1000; i++)
        {
            // Verify Alignment
            if (frames[i] % FRAME_SIZE != 0)
            {
                LOG_ERROR("Frame %d is not aligned!\n", i);
                LOG_ERROR("Frame Alignment Test Failed!\n");
                for (;;) asm volatile("hlt");

            }

            // Verify its above 1MiB
            if (frames[i] < 0x100000)
            {
                LOG_ERROR("Frame %d is not above 1MiB!\n", i);
                LOG_ERROR("Frame Location Test Failed!\n");
                for (;;) asm volatile("hlt");

            }

            // Verify Its unique
            for (int j = 0; j < 1000; j++)
            {
                if (j == i) continue;
                ASSERT(frames[i] != frames[j]);
                if (frames[i] == frames[j])
                {
                    LOG_ERROR("Frame %d is not unique! (matches frame %d)\n", i, j);
                    LOG_ERROR("Frame Uniqueness Test Failed!\n");
                    for (;;) asm volatile("hlt");

                }
            }
        }

        LOG_DEBUG("All frames are aligned, above 1MiB, and unique\n");

        // Free Frames
        for (int i = 0; i < 1000; i++)
        {
            pmm_free_frame(frames[i]);
        }

        free_frames_after = get_pmm_state().free_frames;

        ASSERT(free_frames_before == free_frames_after);
        LOG_DEBUG("Free Frames Before: %ld\n"
                  "         Free Frames After:  %ld\n", free_frames_before, free_frames_after);


        LOG_DEBUG("Test 3: Memory Usage\n");
        uint64_t phys_address = pmm_alloc_frame();
        uint64_t virt_address = phys_address + get_hddm_offset();

        LOG_DEBUG("Writing 0xABCDEF0123456789 to the physical address 0x%lx\n", phys_address);

        *(uint64_t*)virt_address = 0xABCDEF0123456789;

        ASSERT(*(uint64_t*)virt_address == 0xABCDEF0123456789);

        LOG_DEBUG("Reading back the value from the physical address 0x%lx\n", phys_address);
        LOG_DEBUG("Value read: 0x%lx\n", *(uint64_t*)virt_address);

        LOG_DEBUG("Zeroing Frame...\n");

        memset((void*)virt_address, 0, FRAME_SIZE);

        pmm_free_frame(phys_address);

        if (double_free_test)
        {
            LOG_DEBUG("Double Freeing Frame Test...\n");
            LOG_DEBUG("Test is SUCCESSFUL IF THE KERNEL PANICS\n");
            LOG_DEBUG("After test, reboot with flag \"mem.double_free_test\" set to false to continue boot regularly.\n");
            pmm_free_frame(phys_address);
            LOG_ERROR("Double free test failed!\n");
            for (;;) asm volatile("hlt");

        }

        if (out_of_memory_test_2)
        {
            LOG_DEBUG("Out of Memory Test...\n");
            for (;;)
            {
                uint64_t addr = pmm_alloc_frame();
                uint64_t free_frames = get_pmm_state().free_frames;

                LOG_DEBUG("addr: %016lx   free frames: %lu\r", addr, free_frames);

                if (addr == 0)
                {
                    kprintf("\nOut of memory!\n");
                    if (get_pmm_state().free_frames == 0)
                    {
                        kprintf("\n");
                        LOG_DEBUG("Out of memory test successful! Reboot with flag \"mem.oom_test_2\" set to false to continue boot regularly.\n");
                    } else
                    {
                        kprintf("\n");
                        LOG_ERROR("Out of memory test failed! Free frames != 0. Reboot with flag \"mem.oom_test_2\" set to false to continue boot regularly.\n");
                    }
                    for (;;) asm volatile("hlt");

                }

            }
        }

        kprintf("\n\n");
    }

    // Run page translator tests
    if (get_debug_on())
    {
        LOG_DEBUG("Page Translator Tests\n");

        uint64_t test1 = translate((uint64_t)kprintf);
        uint64_t test2 = translate(0x500000 + get_hddm_offset());

        uint64_t test_addr = pmm_alloc_frame();
        uint64_t test3 = translate(0x400000);
        uint64_t test4 = translate(0x400000 | (1ULL << 48));

        LOG_DEBUG("kprintf: Virtual ADDR=%16lx  Physical ADDR=%16lx\n", (uint64_t)kprintf, test1);
        LOG_DEBUG("Test 2:  Virtual ADDR=%16lx  Physical ADDR=%16lx\n", 0x500000 + get_hddm_offset(), test2);
        LOG_DEBUG("Test 3:  Virtual ADDR=%16lx  Physical ADDR=%16lx\n", 0x400000, test3);
        LOG_DEBUG("Test 4:  Virtual ADDR=%16lx  Physical ADDR=%16lx\n", 0x400000 | (1ULL << 48), test4);
    }

    // Run VMM Tests
    if (get_debug_on())
    {
        

        kprintf("\n\n");
        LOG_DEBUG("RUNNING VIRTUAL MEMORY MANAGER TESTS\n");

        // Show original frame_count
        LOG_DEBUG("Original free_frame count: %lu\n", get_pmm_state().free_frames);

        // Translate the VMM_TEST_BASE
        translate(VMM_TEST_BASE);

        // Allocate a frame
        uint64_t frame_addr = pmm_alloc_frame();
        LOG_DEBUG("Allocated new frame\n");

        // Show new frame_count
        LOG_DEBUG("New free_frame count: %lu\n", get_pmm_state().free_frames);

        // Map the frame
        uint64_t virt = vmm_map(get_kernel_pml4_phys(), VMM_TEST_BASE, frame_addr, PTE_WRITABLE);

        if (virt == UINT64_MAX)
        {
            LOG_ERROR("Failed to map frame at VMM_TEST_BASE\n");
            goto post_vmm_test_1;
        }

        LOG_DEBUG("Mapped frame at VMM_TEST_BASE\n");

        translate(virt);

        // Write and read to the frame
        *(uint64_t*)virt = 0x123456789ABCDEF0;
        LOG_DEBUG("Wrote 0x123456789ABCDEF0 to VMM_TEST_BASE\n");
        LOG_DEBUG("Read back: 0x%lx\n", *(uint64_t*)virt);

        // Translate the new mapping as well
        translate(VMM_TEST_BASE);

        // Unmap the frame
        LOG_DEBUG("Unmapping Frame at VMM_TEST_BASE\n");
        vmm_unmap(get_kernel_pml4_phys(), VMM_TEST_BASE);

        // Translate the unmapped frame
        translate(VMM_TEST_BASE);

        post_vmm_test_1:

        // Free frame
        LOG_DEBUG("Freeing Frame\n");
        pmm_free_frame(frame_addr);

        // Show restored free_frame count
        LOG_DEBUG("Restored free_frame count: %lu\n", get_pmm_state().free_frames);

        LOG_DEBUG("Testing mapping inside HHDM (should fail)\n");

        LOG_DEBUG("Allocating frame\n");
        // Check mapping inside hhdm (should fail)

        uint64_t addr = pmm_alloc_frame();

        LOG_DEBUG("Address allocated: 0x%lx\n", addr);
        LOG_DEBUG("Mapping frame\n");
        kprintf("\n");
        uint64_t map = vmm_map(get_kernel_pml4_phys(), addr + get_hddm_offset(), addr, 0);
        
        if (map == UINT64_MAX)
            LOG_DEBUG("Success! VMM Mapper did not map inside HHDM\n");
        else
            LOG_DEBUG("Failure! VMM Mapper did mapped inside HHDM\n");

        pmm_free_frame(addr);


        kprintf("\n");

        LOG_DEBUG("DEMAND PAGING TESTS\n");

        LOG_DEBUG("Frame count: %lu\n", get_pmm_state().free_frames);

        uint64_t *page0 = (uint64_t*)0xFFFFC00000000000;
        uint64_t *page3 = (uint64_t*)0xFFFFC00000003000;
        uint64_t *page7 = (uint64_t*)0xFFFFC00000007000;

        LOG_DEBUG("Writing to page 0, 3, and 7\n");
        *page0 = 0x123456789ABCDEF0;
        *page3 = 0x123456789ABCDEF1;
        *page7 = 0x123456789ABCDEF2;

        LOG_DEBUG("Read back from page 0: 0x%lx\n", *page0);
        LOG_DEBUG("Read back from page 3: 0x%lx\n", *page3);
        LOG_DEBUG("Read back from page 7: 0x%lx\n", *page7);
 

        LOG_DEBUG("Frame count: %lu\n", get_pmm_state().free_frames);

        LOG_DEBUG("VMM Tests completed!\n");

        kprintf("\n\n");
    }

    // Run Heap tests
    if (get_debug_on()) 
    {
        LOG_DEBUG("RUNNING HEAP TESTS\n");

        LOG_DEBUG("Free Frames: %lu\n", get_pmm_state().free_frames);

        LOG_DEBUG("Running heap dump before tests...\n");
        heap_dump();

        heap_stats();

        uint64_t *ptr1 = (uint64_t*)kmalloc(8);
        uint64_t *ptr2 = (uint64_t*)kmalloc(64);
        uint64_t *ptr3 = (uint64_t*)kmalloc(128);

        LOG_DEBUG("Allocated 3 blocks of memory\n");
        heap_dump();

        *ptr1 = 0x123456789ABCDEF0;
        *ptr2 = 0x123456789ABCDEF1;
        *ptr3 = 0x123456789ABCDEF2;

        LOG_DEBUG("Wrote to the 3 blocks of memory\n");
        ASSERT(*ptr1 == 0x123456789ABCDEF0);
        ASSERT(*ptr2 == 0x123456789ABCDEF1);
        ASSERT(*ptr3 == 0x123456789ABCDEF2);

        ASSERT(kfree(ptr2) == 0);
        LOG_DEBUG("Freed ptr2\n");
        heap_dump();

        LOG_DEBUG("Allocating smaller block\n");
        uint64_t *ptr4 = (uint64_t*)kmalloc(16);

        heap_dump();
        
        ASSERT(kfree(ptr1) == 0);
        ASSERT(kfree(ptr4) == 0);
        ASSERT(kfree(ptr3) == 0);

        LOG_DEBUG("Freed all blocks\n");
        
        heap_dump();

        LOG_DEBUG("Double Free test............");
        ASSERT(kfree(ptr3) == -1);
        kprintf("\033[92mPASS\n");

        LOG_DEBUG("Bad Pointer test............");
        ASSERT(kfree((void*)((uint64_t)(ptr3+1))) == -1);
        kprintf("\033[92mPASS\n");

        uint64_t test = 1;
        LOG_DEBUG("Out Of Bounds Pointer test..");
        ASSERT(kfree((void*)&test) == -1);
        kprintf("\033[92mPASS\n");


        kprintf("\n\n");

        LOG_DEBUG("Stress Tests\n");
        LOG_DEBUG("Huge Allocation\n\n");
        LOG_DEBUG("Free Frames: %lu\n", get_pmm_state().free_frames);
        heap_stats();

        uint64_t *ptr5 = (uint64_t*)kmalloc(102400); // 100 KiB

        LOG_DEBUG("Free Frames: %lu\n", get_pmm_state().free_frames);
        heap_stats();

        ASSERT(kfree(ptr5) == 0);

        LOG_DEBUG("Free Frames: %lu\n", get_pmm_state().free_frames);
        heap_stats();

        ASSERT(kmalloc(HEAP_MAX_SIZE + 1) == NULL);

        LOG_DEBUG("Free Frames: %lu\n", get_pmm_state().free_frames);

        kprintf("\n\n");

        LOG_DEBUG("Free Frames: %lu\n", get_pmm_state().free_frames);



    }
}

/**
 * Initialize and test the GDT & IST
 */
static void gdt_idt_init(void)
{
    LOG_INFO("Initializing GDT & IST.................");

    init_gdt();
    init_idt();

    if (get_debug_on()) {
        struct gdtr current;
        asm volatile ("sgdt %0" : "=m"(current));

        uint16_t cs = 0, ss = 0, ds = 0;
        asm volatile ("movw %%cs, %0\n\t"
                      "movw %%ss, %1\n\t"
                      "movw %%ds, %2" :
                      "=r"(cs), "=r"(ss), "=r"(ds) : : "memory");

        LOG_DEBUG("GDT BASE: %lp   GDT LIMIT: %u\n", current.base, current.limit);
        LOG_DEBUG("CS: 0x%x   SS: 0x%x   DS: 0x%x\n\n", cs, ss, ds);

        LOG_DEBUG("GDT HEXDUMP:\n");

        hexdump((void*)current.base, 56);
    }

    kprintf("\033[92mPASS\n");
}

/**
 * Run some kernel self tests
 */
static void kernel_self_tests(void)
{
    LOG_INFO("Kernel Self Tests......................");

    uint64_t memcpy_test_ints[3] = {12345,67890,13579};
    uint32_t memcpy_test_ints_32[6] = {11111,22222,33333,44444,55555,66666};

    uint64_t memmove_test_ints[3] = {12345,67890,13579};
    uint32_t memmove_test_ints_32[6] = {11111,22222,33333,44444,55555,66666};

    bool memcpy_tests = test_memcpy(memcpy_test_ints[0], memcpy_test_ints[1]) &&
                        test_memcpy(memcpy_test_ints[1], memcpy_test_ints[0]) &&
                        test_memcpy(memcpy_test_ints_32[0], memcpy_test_ints_32[1]);

    bool memmove_tests = test_memmove(memmove_test_ints[0], memmove_test_ints[1]) &&
                         test_memmove(memmove_test_ints[1], memmove_test_ints[0]) &&
                         test_memmove(memmove_test_ints_32[0], memmove_test_ints_32[1]);

    bool memset_tests = test_memset(12399027537, 12345) &&
                        test_memset(000, 02020);


    bool memcmp_tests = test_memcmp(1234567890, 2345678901, 1) &&
                        test_memcmp(1234567890, 1234567890, 0) &&
                        test_memcmp(2345678901, 1234567890, -1);

    bool strlen_tests = test_strlen("Hello World", 11) && test_strlen("Hi\n", 3) &&
                        test_strlen("strlen\0 is a function", 6) && test_strlen("123%d456", 8);

    bool gdt_tests = test_access_byte() && test_flag_byte();

    if (!(memcpy_tests && memmove_tests && memset_tests && memcmp_tests && strlen_tests && gdt_tests))
    {
        // If any tests fail
        kprintf("\033[91mFAIL\n");

        if (memcpy_tests) kprintf("                                       MEMCPY Test Failed\n");
        if (memmove_tests) kprintf("                                       MEMMOVE Test Failed\n");
        if (memset_tests) kprintf("                                       MEMSET Test Failed\n");
        if (memcmp_tests) kprintf("                                       MEMCMP Test Failed\n");
        if (strlen_tests) kprintf("                                       STRLEN Test Failed\n");
        if (gdt_tests) kprintf("                                       GDT Test Failed\n");

    } else
    {
        kprintf("\033[92mPASS\n");
    }

    if (get_debug_on()) {
        kprintf("KPRINTF TESTS:  VALUE  (EXPECTED VALUE)\n");
        test_kprintf_values();

        // Visual test for ANSI codes
        kprintf("\nColor Test:\n\n");
        kprintf("FG:        \033[30m#\033[31m#\033[32m#\033[33m#\033[34m#\033[35m#\033[36m#\033[37m#\033[0m\n");
        kprintf("FG BRIGHT: \033[90m#\033[91m#\033[92m#\033[93m#\033[94m#\033[95m#\033[96m#\033[97m#\033[0m\n");
        kprintf("BG:        \033[40m#\033[41m#\033[42m#\033[43m#\033[44m#\033[45m#\033[46m#\033[47m#\033[0m\n");
        kprintf("BG BRIGHT: \033[100m#\033[101m#\033[102m#\033[103m#\033[104m#\033[105m#\033[106m#\033[107m#\033[0m\n");

        kprintf("\nEffect Test:\n\n");
        kprintf("Dim:     \033[2m###\033[0m\n");
        kprintf("Reverse: \033[7m###\033[0m\n");
        kprintf("Hide:    \033[8m###\033[0m\n");

        LOG_ERROR("Test\n");
        LOG_WARN("Test\n");
        LOG_INFO("Test\n");
        LOG_DEBUG("Test\n");

        kprintf("\n");

    }
}