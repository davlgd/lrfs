#ifndef _SYS_SYSMACROS_H
#define _SYS_SYSMACROS_H

#define major(dev) \
  ((unsigned int)((dev) >> 8 & 0xfff | (unsigned int)((unsigned long)(dev) >> 32) & ~0xfff))
#define minor(dev) \
  ((unsigned int)((dev) & 0xff | (unsigned int)((unsigned long)(dev) >> 12) & ~0xff))
#define makedev(major, minor) \
  (((minor) & 0xffUL) | ((major) & 0xfffUL) << 8 \
   | ((minor) & 0xffffff00UL) << 12 | ((major) & 0xfffff000UL) << 32)

#endif
