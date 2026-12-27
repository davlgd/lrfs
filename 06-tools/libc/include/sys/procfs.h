#ifndef _SYS_PROCFS_H
#define _SYS_PROCFS_H

/* The contents of core files, for binutils. Not about the /proc directory. */

#include <sys/types.h>

typedef unsigned long elf_greg_t;
typedef elf_greg_t elf_gregset_t[27];
typedef unsigned int elf_fpregset_t[128];
typedef pid_t lwpid_t;

struct elf_siginfo {
  int si_signo;
  int si_code;
  int si_errno;
};

struct elf_prstatus {
  struct elf_siginfo pr_info;
  short pr_cursig;
  unsigned long pr_sigpend;
  unsigned long pr_sighold;
  pid_t pr_pid, pr_ppid, pr_pgrp, pr_sid;
  struct timeval pr_utime, pr_stime, pr_cutime, pr_cstime;
  elf_gregset_t pr_reg;
  int pr_fpvalid;
};
typedef struct elf_prstatus prstatus_t;

#define ELF_PRARGSZ 80
struct elf_prpsinfo {
  char pr_state, pr_sname, pr_zomb, pr_nice;
  unsigned long pr_flag;
  uid_t pr_uid;
  gid_t pr_gid;
  pid_t pr_pid, pr_ppid, pr_pgrp, pr_sid;
  char pr_fname[16];
  char pr_psargs[ELF_PRARGSZ];
};
typedef struct elf_prpsinfo prpsinfo_t;

typedef elf_gregset_t prgregset_t;
typedef elf_fpregset_t prfpregset_t;

#endif
