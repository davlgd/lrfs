/* The configuration of tcc. */
#define TCC_VERSION "0.9.27"
#define TCC_TARGET_X86_64
#define CONFIG_TCC_STATIC               /* tcc itself does not load any library */

/* Everything lives in /tools. */
#define CONFIG_TCCDIR "/tools/lib/tcc"
#define CONFIG_TCC_CRTPREFIX "/tools/lib"
#define CONFIG_TCC_LIBPATHS "/tools/lib"
#define CONFIG_TCC_SYSINCLUDEPATHS "/tools/lib/tcc/include:/tools/include"

/* Our first compiler knows neither __attribute__ nor the __LINE__ of assert(). */
#ifdef __LRFS_C__
#define __attribute__(list)
#define NDEBUG
#endif
