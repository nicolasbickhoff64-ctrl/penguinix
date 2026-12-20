# Penguinix
Is an "Hobby" Kernel than load the init in the first disk IDE in format fat32 (/bin/init)
# Build
to build, first run: make toolchain
and: make
# Run
to run: make run
# Objective
be abi-compatible with linux i686
# Checklist
# [x] multiboot2 compilant
# [x] i386
# [x] virtual memory map
# [x] Exceptions Handlers (ex: Page fault, General Protect Fault, Breakpoint)
# [x] IRQ Handlers (ex: timer, keyboard)
# [x] Framebuffer Console (1024x768x32)
# [x] userspace
# [x] syscalls
# [x] parcial read() and readv()
# [x] parcial write() and writev()
# [x] uname()
# [x] parcial modify_ldt()
# [x] parcial exit() and exit_group()
# [ ] chdir()
# [ ] chroot()
# [ ] complete open()
# [ ] complete file descriptors
# [ ] getdents()
# [x] parcial TLS
# [x] musl i686 parcially compatible
# [x] Basic signal (SIGSEGV)
# [ ] scheduler
# [ ] complete signals
# [ ] complete userland
# [ ] complete TLS
# [ ] glibc support
# [ ] x86_64
# [ ] NX, SMEP, SMAP
# [ ] Ubuntu rootfs compatible
# [ ] Complete linux support
# [ ] GUI
# [ ] Desktop env
# [ ] ARM64


## Notes
This repo is archived.
