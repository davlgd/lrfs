A base system for x86-64, built from a seed of 257 bytes, on which a complete system can be built. It has no kernel, no boot loader and no package manager: it runs in a container or a chroot.

It contains: PROGRAMS. For Linux, these are only the headers that the C library needs.

- `lrfs-VERSION-x86_64.tar.xz` is the system. [The README](https://github.com/davlgd/lrfs/tree/VERSION#use) tells how to use it and how to check it.
- `lrfs-VERSION-sources.tar` has the sources of all these programs, those of the tools that built them, and this repository. It is not needed to use the system.
- `SHA256SUMS` has the checksums of these two archives.

The licenses of the programs are in `/usr/share/licenses`.
