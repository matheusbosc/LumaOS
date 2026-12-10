# LumaOS - Built for whats next

---

![Build Status](https://img.shields.io/github/actions/workflow/status/matheusbosc/LumaOS/build.yml?style=plastic&label=Build%20Status)
![Architecture](https://img.shields.io/badge/arch-x86_64-blue?style=plastic)
<a href="https://www.gnu.org/licenses/agpl-3.0.en.html">![License](https://img.shields.io/badge/license-AGPL3.0-red?style=plastic&link=https%3A%2F%2Fwww.gnu.org%2Flicenses%2Fagpl-3.0.en.html)</a>
![Version](https://img.shields.io/badge/dynamic/regex?url=https%3A%2F%2Fraw.githubusercontent.com%2Fmatheusbosc%2FLumaOS%2Frefs%2Fheads%2Fmaster%2Fconf%2Finfo.json&search=%22version_major%22%5Cs*%3A%5Cs*(%5Cd%2B)%2C%5Cs*%22version_minor%22%5Cs*%3A%5Cs*(%5Cd%2B)%2C%5Cs*%22version_build%22%5Cs*%3A%5Cs*(%5Cd%2B)&replace=%241.%242.%243&style=plastic&label=version&color=purple)

Welcome to the official LumaOS documentation.

This documentation provides technical information about
the architecture, internal components, implementation,
and development of LumaOS.

## Contents

<!--! [TOC] -->

- [About](#about)
- [Features](#features)
- [Architecture](#architecture)
- [Getting Started](#getting-started)
  - [Build Dependencies](#build-dependencies)
  - [Compiling](#compiling)
  - [Running in QEMU](#running-in-qemu)
- [Project Layout](#project-layout)
- [Roadmap](#roadmap)
- [Documentation](#documentation)
- [Contributing](#contributing)
- [License](#license)

<a id="about"></a>
## About

LumaOS is an experimental OS & kernel. Built completely from scratch

### Why it was started?
I started development on LumaOS because I was interested in **learning OS development** and **low-level system development**. I also was interested in the **challenge** of OS development and wanted to work on a project that could not only be impressive, but also **useful**.

### Why does it stand out?
LumaOS isn't just like any other hobby operating system. LumaOS right now is focused on **developers**, but it won't have a complicated GUI, it has a **simple, sleek interface** that is easy for everyone to use. In the future, it will be a **general purpose** Operating System.

### My Vision
My final goal for LumaOS is for it to become a **sleek and modern** general purpose Operating System that is **easy and intuitive** to use for anyone, whether they are tech-savy or not.

---

<a id="features"></a>
## Features

|Implemented|Planned|
|-----------|-------|
|UEFI Boot with Limine Bootloader|Physical & Virtual Memory Allocator|
|x86_64 Kernel boots (UEFI & BIOS)|Heap Allocator|
|Serial & Framebuffer console output|Keyboard input|
|PSF1 & PSF2 Font rendering|Filesystem|
|Memory Map Parsing|Userspace|
|Interrupt Handling|Graphical Desktop Environment|
||More...|

This is only the beginning, there is much more to come...

---

<a id="architecture"></a>
## Architecture

|Category|Value|
|------------|------|
|Supported Architectures|x86_64|
|Supported Bootloaders|Limine|
|Supported Boot Protocols|Limine|
|Kernel Language|C, Assembly|
|Assembly|x86_64 Assembly|
|Kernel Type|Monolithic|

---

<a id="getting-started"></a>
## Getting Started

<a id="build-dependencies"></a>
### Build Dependencies
|Dependency|Version|Description|
|-|-|-|
|x86_64-elf-binutils|2.47-1|Utilities and programs to assemble and manipulate the binaries for the OS|
|x86_64-elf-gcc|16.2.0-1|GCC cross compiler for x86_64-elf|
|nasm|3.02-1|Used to assemble .asm files|
|make|4.4.1-3|Run the necessary commands to build the OS in the makefile|
|qemu (qemu-system-x86_64)|11.1.3-1|(Optional) Used to run the OS in a virtual machine without running it on a physical machine|
|edk2-ovmf|202608-1|(Optional) UEFI Firmware for running OS in QEMU or other vm's|

*Version specified is the version used in development, other program versions may work.*

<a id="compiling"></a>
### Compiling
To compile the kernel and OS, run `make clean && make all` in the project's directory. This will automatically build all the necessary file and assemble them all. This also creates a bootable ISO automatically.

### Find OVMF UEFI firmware (Optional)
If you plan on running the OS in QEMU or in a virtual machine, you need to locate your OVMF firmware that was installed with `edk2-ovmf`. The file should look like `/usr/share/edk2/x64/OVMF.4m.fd`. Replace that line in the `Makefile` with your file path to run UEFI properly.

<a id="running-in-qemu"></a>
### Running In QEMU
To run in QEMU, run `make run` or `make run-bios`. To run headless, run `make run-headless` and access the display through vnc at port 5900 (display 0).

---

<a id="project-layout"></a>
## Project Layout

```shell
lumaOS/    # Main OS directory
├── kernel/             # Kernel Code files
│   ├── docs/           # Documentation
│   ├── doxygen_docs/   # Doxygen generated documentation
│   ├── src/            # Kernel Source Files
│   │   ├── arch/___/           # Architecture dependent code 
│   │   │       ├── boot/       # Boot Utilities and code
│   │   │       ├── cpu/        # CPU utilities
│   │   │       ├── interrupts/ # Interrupt system and handler code
│   │   │       ├── io/         # I/O Code
│   │   │       └── memory/     # Architecture dependent memory management code
│   │   │
│   │   ├── drivers/            # Drivers 
│   │   ├── fs/                 # Filesystem Code
│   │   ├── include/            # Kernel header files
│   │   ├── kernel/             # Main kernel code
│   │   ├── lib/                # Useful libraries and tools
│   │   └── mm/                 # Memory Management code (Architecture independent)
│   │
│   ├── font.psf  # Default console psf font
│   └── linker.ld # Linker configuration
│
├── limine-bin/     # Limine Bootloader files
│
├── out/   # File output from builds
│   ├── arch/.../   # Compiled object files
│   ├── drivers/    # Compiled object files
│   ├── .../        # Compiled object files
│   │
│   ├── kernel.elf  # The kernel executable file
│   └── build.iso   # The bootable ISO file
│
├── Makefile      # Make configuration and steps
├── limine.conf   # Limine configuration
└── serial.log    # Output from the OS to the serial port when run in qemu


```

---

<a id="roadmap"></a>
## Roadmap

### Kernel
- [x] Bootloader integration
- [x] Serial output
- [x] Framebuffer console
- [x] Physical memory manager
- [x] Virtual memory manager
- [x] Interrupt handling

### Drivers
- [x] Keyboard (not fully complete)
- [x] Timer (not fully complete)
- [ ] Storage

### Userspace
- [ ] System calls
- [ ] Process management
- [ ] User programs

### GUI
- [ ] Window manager
- [ ] Graphics subsystem
- [ ] Desktop environment

### Utility Programs
- [ ] Command Line Utilities
- [ ] Text/File editor
- [ ] Cross-Compiler

---

<a id="documentation"></a>
## Documentation

LumaOS documentation is available in the `docs` directory.

| Document | Description |
|---|---|
| [Bootloader](docs/kernel/bootloader.md) | Bootloader configuration and supported flags |

---

<a id="contributing"></a>
## Contributing

Any requests, tips, or recommendations can be submitted via the GitHub issues page.

---

<a id="license"></a>
## License

The code for this project is licensed under the GNU AGPL-3.0 License. To view this license, visit [https://www.gnu.org/licenses/agpl-3.0.en.html](https://www.gnu.org/licenses/agpl-3.0.en.html) or the [LICENSE.md](LICENSE) file
