#ifndef _BYTESWAP_H
#define _BYTESWAP_H

#define bswap_16(n) \
  ((unsigned short)(((n) & 0xff) << 8 | ((n) >> 8 & 0xff)))
#define bswap_32(n) \
  (((n) & 0xffU) << 24 | ((n) & 0xff00U) << 8 | ((n) >> 8 & 0xff00U) | ((n) >> 24 & 0xffU))
#define bswap_64(n) \
  ((unsigned long)bswap_32((n) & 0xffffffffUL) << 32 | bswap_32((unsigned long)(n) >> 32))

#endif
