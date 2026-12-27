# Runs the whole chain, from the seed, in an empty file system: no shell, no library, no
# other program, only the sources. Writes the system to ./system:
#   docker build --output system .
# A stage can be built alone: docker build --target cc --output out .

# VERSIONS. Those of all the programs that are not written for this project: this is the only place
# to change them. The README tells how, and tests/new-versions.py tells which ones are outdated.
FROM scratch AS sources
ADD --checksum=sha256:1217fc41ac7fb1f310c8c32b9c6c009cc769398d4b367b6aa57be0bb3ea8c1ef https://mirrors.kernel.org/gnu/glibc/glibc-2.44.tar.gz /dist/glibc.tar
ADD --checksum=sha256:071d00a097579e5ef7ce97fc4a9e58e73fd3503c0a013c765c970370a5a53b9b https://mirrors.kernel.org/gnu/gcc/gcc-16.2.0/gcc-16.2.0.tar.gz /dist/gcc.tar
ADD --checksum=sha256:15f5abd0db9cf8ea116f516a9ce12bc1cefef491ef9e50942868093d8f92a6f3 https://mirrors.kernel.org/gnu/binutils/binutils-2.47.tar.gz /dist/binutils.tar
ADD --checksum=sha256:0d5cd86965f869a26cf64f4b71be7b96f90a3ba8b3d74e27e8e9d9d5550f31ba https://mirrors.kernel.org/gnu/bash/bash-5.3.tar.gz /dist/bash.tar
ADD --checksum=sha256:909c8dd6aab6bd0defe230c6216e7a6cb4f602cf184b723e41adee1956607360 https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.18.71.tar.gz /dist/linux.tar
ADD --checksum=sha256:34f9ea6ff8636f2c9241153b9114eefa9e65674a45318ae1ef95bb5f31c53bb2 https://busybox.net/downloads/busybox-1.38.0.tar.bz2 /dist/busybox.tar
ADD --checksum=sha256:dd16fb1d67bfab79a72f5e8390735c49e3e8e70b4945a15ab1f81ddb78658fb3 https://mirrors.kernel.org/gnu/make/make-4.4.1.tar.gz /dist/make.tar
ADD --checksum=sha256:38ae59f7a30bf9c108193cc5c25fbb06014f21e230c7ede2eff614f7b7c37ed8 https://mirrors.kernel.org/gnu/m4/m4-1.4.21.tar.gz /dist/m4.tar
ADD --checksum=sha256:06c9e13bdf7eb24d4ceb6b59205a4f67c2c7e7213119644430fe82fbd14a0abb https://mirrors.kernel.org/gnu/bison/bison-3.8.2.tar.gz /dist/bison.tar
ADD --checksum=sha256:79c46f5de14401663c63c8df4fc45c3bda76f6329d73b213523a7c71f32f7243 https://mirrors.kernel.org/gnu/gawk/gawk-5.4.2.tar.gz /dist/gawk.tar
ADD --checksum=sha256:ac28211a7cfb609bae2e2c8d6058d66c8fe96434f740cf6fe2e47b000d1c20cb https://mirrors.kernel.org/gnu/gmp/gmp-6.3.0.tar.bz2 /dist/gmp.tar
ADD --checksum=sha256:826cbb24610bd193f36fde172233fb8c009f3f5c2ad99f644d0dea2e16a20e42 https://mirrors.kernel.org/gnu/mpfr/mpfr-4.2.2.tar.gz /dist/mpfr.tar
ADD --checksum=sha256:91204cd32f164bd3b7c992d4a6a8ce6519511aadab30f78b6982d0bf8d73e931 https://mirrors.kernel.org/gnu/mpc/mpc-1.4.1.tar.xz /dist/mpc.tar
ADD --checksum=sha256:10eecd69e248a3c78c8103acbedb28eaa40e8d411f0f2bc779ba1c016daa78f9 https://mirrors.kernel.org/gnu/coreutils/coreutils-9.13.tar.xz /dist/coreutils.tar
ADD --checksum=sha256:4d179ffaf92ec4dcec541f7c032be1c3b9a1856f4970adb95a505221702f5277 https://mirrors.kernel.org/gnu/sed/sed-4.10.tar.gz /dist/sed.tar
ADD --checksum=sha256:badda546dfc4b9d97e992e2c35f3b5c7f20522ffcbe2f01ba1e9cdcbe7644cdc https://mirrors.kernel.org/gnu/grep/grep-3.12.tar.gz /dist/grep.tar
ADD --checksum=sha256:14d55e32063ea9526e057fbf35fcabd53378e769787eff7919c3755b02d2b57e https://mirrors.kernel.org/gnu/tar/tar-1.35.tar.gz /dist/tar.tar
ADD --checksum=sha256:545886cf57fa88a65e967fbf705903d7fcb2567c82c7342493e82e8d7b1a210b https://mirrors.kernel.org/gnu/gzip/gzip-1.15.tar.gz /dist/gzip.tar
ADD --checksum=sha256:5be181b27ec38aad2450080661a64e4a1752bb29b7d5052bf0a02a70f623f9b2 https://mirrors.kernel.org/gnu/diffutils/diffutils-3.12.tar.gz /dist/diffutils.tar
# The official corrections of this version of bash, in order. A newer one contains them.
# From another server: Docker asks for all these files at once, and too many requests to the same
# one are refused.
ADD --checksum=sha256:1f608434364af86b9b45c8b0ea3fb3b165fb830d27697e6cdfc7ac17dee3287f https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-001 /dist/bash-001.patch
ADD --checksum=sha256:e385548a00130765ec7938a56fbdca52447ab41fabc95a25f19ade527e282001 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-002 /dist/bash-002.patch
ADD --checksum=sha256:f245d9c7dc3f5a20d84b53d249334747940936f09dc97e1dcb89fc3ab37d60ed https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-003 /dist/bash-003.patch
ADD --checksum=sha256:9591d245045529f32f0812f94180b9d9ce9023f5a765c039b852e5dfc99747d0 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-004 /dist/bash-004.patch
ADD --checksum=sha256:cca1ef52dbbf433bc98e33269b64b2c814028efe2538be1e2c9a377da90bc99d https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-005 /dist/bash-005.patch
ADD --checksum=sha256:29119addefed8eff91ae37fd51822c31780ee30d4a28376e96002706c995ff10 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-006 /dist/bash-006.patch
ADD --checksum=sha256:c0976bbfffa1453c7cfdd62058f206a318568ff2d690f5d4fa048793fa3eb299 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-007 /dist/bash-007.patch
ADD --checksum=sha256:097cd723cbfb8907674ac32214063a3fd85282657ec5b4e544d2c0f719653fb4 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-008 /dist/bash-008.patch
ADD --checksum=sha256:eee30fe78a4b0cb2fe20e010e00308899cfc613e0774ebb3c8557a1552f24f8c https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-009 /dist/bash-009.patch
ADD --checksum=sha256:cf76f1cce2ea300c18bff9f002d21f280cc931acd17c28518110b93fe6e72569 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-010 /dist/bash-010.patch
ADD --checksum=sha256:0298df8f5ea2a31d3be43ed7d269c5b3c7c342dd5b570bea7f64d66dcbbe7531 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-011 /dist/bash-011.patch
ADD --checksum=sha256:d71379b39bebaedaf123414414e77fb458a0a43b9ad3116594c6df7ca6754573 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-012 /dist/bash-012.patch
ADD --checksum=sha256:042f9cda967e24bf4211944697441e93d06ff42b4b998629a98a1b249279f200 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-013 /dist/bash-013.patch
ADD --checksum=sha256:bd4360b401d38507e358783dcad8536a99c6789f0d3a5bd0cfb8c4a34144696c https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-014 /dist/bash-014.patch
ADD --checksum=sha256:55b79ceee2fc27f6767eed697e939a7eb2fe2a28c01556bd75f18d581014f46e https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-015 /dist/bash-015.patch
ADD --checksum=sha256:9ea29b266b7d24cb34d0ff3f1c4631e4d527bfe2d1ef15d17cdb924bf31ef767 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-016 /dist/bash-016.patch
ADD --checksum=sha256:443b927b45c1558ca72052410f8b8f6e5152b617ed707061a2781d4375b0d1c3 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-017 /dist/bash-017.patch
ADD --checksum=sha256:ae715d76c50341d7d7095e9a8d2eeed1ca9546152c2ac7289206f90cf30ac697 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-018 /dist/bash-018.patch
ADD --checksum=sha256:a25c581e4d0057dea3833918438a930e2e86ee4c6dc17fe15267b7f04cbc4e3d https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-019 /dist/bash-019.patch
ADD --checksum=sha256:df217ed3a9122aa2286d9b67bbe348661b6a9db262b580c29150dae55d532896 https://ftp.gnu.org/gnu/bash/bash-5.3-patches/bash53-020 /dist/bash-020.patch
# FIXED: the chain needs these ones. The tcc that 05-libc corrects, the last GCC written in C, and
# one from the oldest series that can compile the GCC above.
ADD --checksum=sha256:de23af78fca90ce32dff2dd45b3432b2334740bb9bb7b05bf60fdbfc396ceb9c https://download-mirror.savannah.gnu.org/releases/tinycc/tcc-0.9.27.tar.bz2 /dist/tcc.tar
ADD --checksum=sha256:ddbaa583c5d4e4f0928bf15d9f6b6c283349e16eedc47bde71e1b813f6f37819 https://mirrors.kernel.org/gnu/gcc/gcc-4.7.4/gcc-4.7.4.tar.gz /dist/gcc4.tar
ADD --checksum=sha256:3aabce75d6dd206876eced17504b28d47a724c2e430dbd2de176beb948708983 https://mirrors.kernel.org/gnu/gcc/gcc-5.5.0/gcc-5.5.0.tar.gz /dist/gcc5.tar

# Steps 0 to 3: from the seed to a small C compiler.
FROM --platform=linux/amd64 scratch AS small
WORKDIR /src
COPY 00-seed 00-seed
COPY 01-hex1 01-hex1
COPY 02-asm 02-asm
COPY 03-cc 03-cc
COPY examples examples
WORKDIR /out
RUN --network=none ["/src/00-seed/seed", "/out/seed", "/src/00-seed/seed.hex0"]
RUN --network=none ["/out/seed", "/out/hex1", "/src/01-hex1/hex1.hex0"]
RUN --network=none ["/out/hex1", "/out/asm", "/src/02-asm/asm.hex1"]
RUN --network=none ["/out/asm", "/out/cc", "/src/03-cc/x86.def", "/src/03-cc/cc.asm"]
RUN --network=none ["/out/cc", "/out/hello", "/src/examples/hello.c"]
RUN --network=none ["/out/hello"]

FROM scratch AS cc
COPY --from=small /out /

# Steps 4 to 6: a fuller C compiler, tcc, then the usual tools, in /tools.
FROM --platform=linux/amd64 scratch AS tools
WORKDIR /build
COPY --from=small /out/cc /tools/bin/cc
COPY 04-c /src/04-c
COPY 05-libc /src/05-libc
COPY 06-tools /src/06-tools
COPY --from=sources /dist/tcc.tar /dist/busybox.tar /dist/gawk.tar /dist/make.tar /dist/binutils.tar /dist/m4.tar /dist/bison.tar /dist/
RUN --network=none ["/tools/bin/cc", "/tools/bin/run", "/src/04-c/run.c"]
RUN --network=none ["/tools/bin/run", "/src/04-c/build"]
RUN --network=none ["/tools/bin/run", "/src/05-libc/build"]
RUN --network=none ["/tools/bin/run", "/src/06-tools/build"]

# Step 7: GCC 4.7 then GCC 5.5, still in /tools.
FROM tools AS gcc
COPY 07-gcc /src/07-gcc
COPY --from=sources /dist/gmp.tar /dist/mpfr.tar /dist/mpc.tar /dist/gcc4.tar /dist/gcc5.tar /dist/
RUN --network=none ["/tools/bin/sh", "/src/07-gcc/build"]

# Step 8: the new system, in /system/x86_64-pc-linux-gnu.
FROM gcc AS new
COPY licenses.sh /src/
COPY 08-system /src/08-system
COPY --from=sources /dist/gcc.tar /dist/linux.tar /dist/glibc.tar /dist/bash* /dist/
RUN --network=none ["/tools/bin/sh", "/src/08-system/build"]

# Step 9: in this system, now in /, what it lacks to build the others. Written to /system.
FROM --platform=linux/amd64 scratch AS base
COPY --from=new /system/x86_64-pc-linux-gnu /
COPY --from=tools /tools/bin/busybox /tools/bin/make /tools/bin/
COPY LICENSE licenses.sh /src/
COPY 09-base /src/09-base
COPY --from=sources /dist/coreutils.tar /dist/sed.tar /dist/grep.tar /dist/gawk.tar /dist/tar.tar /dist/gzip.tar /dist/make.tar /dist/diffutils.tar /dist/
RUN --network=none ["/bin/sh", "/src/09-base/build"]

# The system alone, without the tools and sources that made it.
FROM scratch AS system
COPY --from=new /system/x86_64-pc-linux-gnu /
COPY --from=base /system /
