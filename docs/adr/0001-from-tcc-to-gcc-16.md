# 1. From tcc to GCC 16

Accepted on 28 December 2026. Steps 5 to 8 of this repository follow it, in place of a route with GCC 10.5 and glibc 2.25.

## The question

Step 5 ends with `tcc`, a C compiler small enough to be compiled by the one that we wrote for step 4. The system should have recent versions of the main programs: GCC 16.2, glibc 2.44 and binutils 2.47. But `tcc` does not know C++, while GCC 16 is written in C++14, and glibc 2.44 needs GCC 12.1 or newer. Other compilers must come first, and this document explains which ones we chose.

We looked for few compilers to build, then for few changes in their sources. The time taken by the whole chain came last: a slower step with a program as its authors released it is better than a faster one with changes that we would have to maintain. The route also had to be usable later for arm64 and riscv64, and its result had to be easy to check.

## The decision

| Order | Program | Compiled by | Role |
|---|---|---|---|
| 1 | GCC 4.7.4 | `tcc` | the last version written in C, which also compiles C++ |
| 2 | GCC 5.5 | GCC 4.7.4 | from the oldest series that the authors of GCC 16 support |
| 3 | GCC 16.2 | GCC 5.5 | a temporary compiler, which only builds the system |
| 4 | glibc 2.44, C++ library, binutils 2.47, bash 5.3 | the first GCC 16.2 | the rest of the system |
| 5 | GCC 16.2 | the first GCC 16.2 | the compiler of the system |

GCC 16.2 is compiled twice. The first one is made by an old compiler and uses our small C library. The second one is made by GCC 16.2 itself and uses glibc, so nothing in it comes from the older compilers.

The C and C++ code of these versions of GCC is not changed. Only one script is, the same in the three versions: it copied some headers of the system to correct them, but the headers of glibc and of our small library do not need it. For the C++ library of GCC 16.2, one answer of `configure` is also corrected, to use the character conversions of glibc.

A few lines of binutils, glibc, BusyBox and m4 are also changed, mostly because our first tools are simpler than the usual ones. These changes are the same for all the routes below, so they play no part in the choice.

On four cores with 16 GB of memory, this takes 30 to 50 minutes from the end of step 5 to the end of step 8.

## Why the result can be trusted

Before writing these steps, we built the system in four ways: by the route above, without GCC 5.5, with EDG, a C++ compiler that shares nothing with GCC, and with the GCC of Debian 13. Each of them gave the same 4,020 files, links and directories, byte for byte. An error put in the system by one of the older compilers would have appeared as a difference between two of them.

The recipes have changed since then: with step 9, the system now has 4,094 entries. This route and the GCC of Debian still give the same ones, whose hash is in `SHA256SUMS`. `tests/all.sh` makes this comparison again.

Starting from Debian would be much faster, but its GCC was compiled by an older one, and so on back to programs that nobody can check any more. This project exists to avoid that. Debian is only a witness here, which shows that the longer way leads to the same place.

The choice can therefore change later. A better route only has to give the same system, and nothing after it will have to change.

## The other routes

All the routes of the table were tried, some only in part. GCC 16.2 counts as two compilers when it is built twice. The times go from the end of step 5 to the finished system, and add the work of all the cores. They come from a larger machine that was also busy with other trials, so a few minutes more or less mean nothing. With "about", some parts were measured with another route.

| Route | Compilers | Changes in the sources | Built | Processor time |
|---|---|---|---|---|
| **GCC 4.7.4, 5.5, 16.2 twice** | 4 | none in the code of GCC | everything | 2 h 45 |
| GCC 4.7.4, 5.5, 16.2 once | 3 | none in the code of GCC | everything | 1 h 45 |
| GCC 4.7.4, 16.2 twice | 3 | 60 lines of GCC 16 | everything | about 3 h |
| GCC 4.7.4, 16.2 once | 2 | 60 lines of GCC 16 | everything | about 2 h |
| GCC 4.7.4, 9.5 or 10.5, 16.2 twice | 4 | none in the code of GCC | up to the first GCC 16.2 | about 3 h 05 |
| EDG 5.1, GCC 16.2 twice | 3 | 7 changes in EDG, 440 new lines | all but the second GCC 16.2 | about 6 h |
| EDG 5.1, GCC 5.5, 16.2 twice | 4 | 5 changes in EDG, 300 new lines | up to the first GCC 16.2 | about 3 h 20 |
| EDG 5.1, EDG 7.0, GCC 16.2 twice | 4 | 8 changes in EDG and GCC, 420 new lines | everything | about 6 h 15 |

### GCC 16 only once

This is the closest route, and it does better than ours on the three points that we compared: one compiler less, no more changes, and less time. The first GCC 16.2 stays in the system. It is as fast as the second one, and everything outside GCC is the same.

It would however be the only program of the system compiled by GCC 5.5 and linked with our small C library, so its bytes would depend on the route. To check it, GCC 16.2 would have to be compiled again. We prefer to do this in the chain itself, and to give the system a compiler that anyone can compare with the one obtained by another route.

This route is also only for x86-64. On arm64 and riscv64, the compiler of the system must be built by another GCC 16 that runs on x86-64. With two builds, the same steps serve for the three processors, apart from their own binutils and the place of some libraries. This costs one more hour of processor time on x86-64, which is about a quarter of an hour on four cores.

### Without GCC 5.5

GCC 4.7.4 only knows a part of C++11, but it can compile GCC 16.2 when about 60 lines are written in an older style. With a single GCC 16.2, this is the shortest route that we found. But the authors of GCC only support GCC 5.4 and newer, so we would have to adapt these lines to each new version. We prefer to build one more compiler, which takes less than half an hour and then compiles GCC 16 twice as fast.

### EDG

EDG translates C++ into C. It was a commercial product for more than thirty years, and [became open source](https://edgcpp.org/announcement/) in September 2026. The sources of its older versions are public too, which makes this route possible.

Version 5.1 is the last one written in C, so `tcc` can compile it, then the C that it produces. This gives GCC 16.2 without any older GCC. But `tcc` does not optimize, so this GCC is correct but takes three to four times longer to compile what follows.

Building GCC 5.5 in between removes most of this delay, but the chain then has as many compilers as ours. EDG 7.0 is closer to the current C++, and does not make the chain faster, since it also has to be compiled by `tcc` in the end. In all cases, EDG needs a C++ library, corrections, and a command that behaves like `g++`, which we would have to write and maintain.

### Other ideas

We found no other C++ compiler that is written in C and recent enough, although a search cannot prove that there is none. Clang 3.4, the last version that only needs C++98, might replace GCC 5.5, but we only used it to read the sources of GCC 16. It takes longer to compile, needs Python and a newer C++ library, and some lines of GCC 16 would have to change.

[FTLC](https://github.com/rysana-os/ftlc) is a compiler for C and C++23, first published in December 2026. It is written in C++23 itself, and its authors ask for GCC 14 or newer to compile it for the first time. It therefore comes too late to replace one of our compilers, which are needed to reach that point. At best, it would make the route with EDG faster, at the price of at least one more step and of a program that is still very young.

We also tried to compile glibc 2.44 before GCC 16.2, which would then be compiled only once. GCC 5.5 lacks features that glibc uses. GCC 10.5 can do it after two small changes in glibc, whose authors ask for GCC 12.1 or newer.

## What follows from this choice

These trials found many more mistakes in `tcc` 0.9.27 than the ones already known, each of them described in `05-libc/corrections`. Most of them turned correct programs into wrong ones without any message, so step 5 corrects them too. We compiled GCC 4.7.4 with and without these corrections, then once more by itself, and the two results were the same, byte for byte.

Step 6 builds recent versions of the usual tools instead of old ones, because `tcc` can compile them. GCC 4.7.4 also accepts recent versions of the libraries that it needs, so GCC 4.7.4 and 5.5 are the only old programs left after `tcc`.

The system was also built for arm64 and riscv64, and C and C++ programs made for them ran in an emulator. That trial started from the GCC of Debian, and remains to be done from the end of this route.

A future version of GCC may refuse to be compiled by GCC 5.5. GCC 9.5 or 10.5, which GCC 4.7.4 can compile too, can then take its place without changes in their code, for about 25 more minutes of processor time.

The chain may do without `tcc` one day. With about 850 new or changed lines, the compiler of step 4 can compile the C and C++ compilers of GCC 4.7.4. On the 1,050 C files that we tried, the result wrote the same code as the one compiled by `tcc`. The compiler of step 4 cannot build all of GCC yet, and nothing would change after GCC 4.7.4 if it did.
