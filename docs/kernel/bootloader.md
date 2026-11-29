<!--! \page bootloader Bootloader -->
<!--! \cond DOXYGEN -->
# Bootloader
<!--! \endcond -->

---

<!--! [TOC] -->

## Overview

LumaOS uses the Limine bootloader for ease of use and development. It allows me to focus on developing the OS faster and not have to focus on implementing every little thing that I would have to with a bootloader such as GRUB.

## Bootloader Information

| Property | Value |
|---|---|
| Bootloader | Limine |
| Boot Protocol | Limine Boot Protocol |
| Supported Architectures | x86_64 |
| Firmware Interfaces | BIOS, UEFI |
| Configuration File | `conf/limine.conf` |

## Bootloader Configuration

### Configuration File

**File:** `limine.conf`

Describe the purpose and structure of the Limine configuration file.

### Configuration Entries

| Entry | Description | Default |
|---|---|---|
| `protocol` | Boot protocol used | `limine`|
| `path` | Kernel image path | `boot():/kernel`|
| `cmdline` | Kernel command-line arguments | ` `|

### Kernel Command-Line Arguments

Document the arguments accepted by LumaOS during boot.

| Argument | Description | Accepted Values | Default |
|---|---|---|---|
| log_level|What logging level the kernel will display. Accepts either an integer or string.|0/error, 1/warn, 2/info, 3/debug|2/info|
| debug|Should the kernel display debug statements. All the following arguments require the debug tag to be `true`|true, false|false |
| mem.oom_test_1|Test the physical memory manager out of memory handler (test v1). If `true`, boot ends early and cannot continue. **REQUIRES DEBUG**|true, false|false |
| mem.oom_test_2|Test the physical memory manager out of memory handler (test v2). If `true`, boot ends early and cannot continue. **REQUIRES DEBUG**|true, false|false |
| mem.double_free_test|Test the physical memory manager double free handler. If `true`, boot ends early and cannot continue. **REQUIRES DEBUG**|true, false|false |

## Build and Boot Integration

Limine is integrated directly into the kernel, so it cannot be replaced unless you rebuild the kernel.

- Bootloader binaries: `limine-bin/`
- Configuration file: `conf/limine.conf`
- Kernel image location: `out/kernel.elf`
- ISO: `out/lumaos_v#.#.#.iso`

## References

- [Limine Bootloader](https://github.com/limine-bootloader/limine)
- [Limine Protocol Specification](https://github.com/limine-bootloader/limine-protocol)

---

*Last updated: 2026-11-29*