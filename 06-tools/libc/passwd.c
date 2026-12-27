/* Users and groups, from /etc/passwd and /etc/group. Without these files, there is root. */

#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "libc.h"

/* The next line of a file, cut in fields. The first call opens it. */
struct database {
  const char *file, *without;           /* what to read when there is no file */
  FILE *stream;
  int state;                            /* 0 not opened yet, 1 opened, 2 at the end */
  char *line;
  size_t size;
};

static int next(struct database *d, char **fields, int count)
{
  int i, c;

  if (d->state == 0) {
    d->state = 1;
    d->stream = fopen(d->file, "re");
    if (!d->stream) {
      d->state = 2;
      free(d->line);
      d->line = strdup(d->without);
      d->size = d->line ? strlen(d->line) + 1 : 0;
      if (!d->line) return 0;
      goto cut;
    }
  }
  do {
    if (d->state == 2 || getline(&d->line, &d->size, d->stream) < 0) {
      d->state = 2;
      return 0;
    }
    c = *d->line;
  } while (c == '#' || c == '\n' || c == '+' || c == '-');
cut:
  {
    char *p = d->line;
    p[strcspn(p, "\n")] = 0;
    for (i = 0; i < count; i++) {
      fields[i] = p;
      p += strcspn(p, ":");
      if (*p) *p++ = 0;
    }
  }
  return 1;
}

static void restart(struct database *d)
{
  if (d->stream) fclose(d->stream);
  d->stream = 0;
  d->state = 0;
}

/* A program can search in the middle of a walk through all entries: each of the two has its
   own place in the file, and its own result. */
#define USERS { "/etc/passwd", "root:x:0:0:root:/:/bin/sh", 0, 0, 0, 0 }
#define GROUPS { "/etc/group", "root:x:0:", 0, 0, 0, 0 }
static struct database user_walk = USERS, user_search = USERS;
static struct database group_walk = GROUPS, group_search = GROUPS;

static struct passwd *next_user(struct database *d, struct passwd *user)
{
  char *field[7];

  if (!next(d, field, 7)) return 0;
  user->pw_name = field[0];
  user->pw_passwd = field[1];
  user->pw_uid = atoi(field[2]);
  user->pw_gid = atoi(field[3]);
  user->pw_gecos = field[4];
  user->pw_dir = field[5];
  user->pw_shell = field[6];
  return user;
}

struct passwd *getpwent(void)
{
  static struct passwd user;
  return next_user(&user_walk, &user);
}

void setpwent(void) { restart(&user_walk); }
void endpwent(void) { restart(&user_walk); }

/* By name, or by number if there is no name. */
static struct passwd *find_user(const char *name, uid_t uid)
{
  static struct passwd found;
  struct passwd *user;
  restart(&user_search);
  while ((user = next_user(&user_search, &found))) {
    if (name ? !strcmp(user->pw_name, name) : user->pw_uid == uid) break;
  }
  restart(&user_search);
  return user;
}

struct passwd *getpwnam(const char *name) { return find_user(name, 0); }
struct passwd *getpwuid(uid_t uid) { return find_user(0, uid); }

struct group_entry {
  struct group group;
  char **members;                       /* where group.gr_mem was allocated */
};

static struct group *next_group(struct database *d, struct group_entry *entry)
{
  struct group *group = &entry->group;
  char *field[4], *p, *rest;
  size_t n = 0;

  if (!next(d, field, 4)) return 0;
  for (p = field[3]; *p; p++) if (*p == ',') n++;
  p = realloc(entry->members, (n + 2) * sizeof *entry->members);
  if (!p) return 0;
  entry->members = (char **)p;
  n = 0;
  for (p = strtok_r(field[3], ",", &rest); p; p = strtok_r(0, ",", &rest)) entry->members[n++] = p;
  entry->members[n] = 0;
  group->gr_name = field[0];
  group->gr_passwd = field[1];
  group->gr_gid = atoi(field[2]);
  group->gr_mem = entry->members;
  return group;
}

struct group *getgrent(void)
{
  static struct group_entry entry;
  return next_group(&group_walk, &entry);
}

void setgrent(void) { restart(&group_walk); }
void endgrent(void) { restart(&group_walk); }

static struct group_entry group_found;

static struct group *find_group(const char *name, gid_t gid)
{
  struct group *group;
  restart(&group_search);
  while ((group = next_group(&group_search, &group_found))) {
    if (name ? !strcmp(group->gr_name, name) : group->gr_gid == gid) break;
  }
  restart(&group_search);
  return group;
}

struct group *getgrnam(const char *name) { return find_group(name, 0); }
struct group *getgrgid(gid_t gid) { return find_group(0, gid); }

int getgrouplist(const char *user, gid_t first, gid_t *list, int *n)
{
  static struct group_entry entry;
  struct database all = GROUPS;
  struct group *group;
  int count = 0, i;

  if (count < *n) list[count] = first;
  count++;
  while ((group = next_group(&all, &entry))) {
    if (group->gr_gid == first) continue;
    for (i = 0; group->gr_mem[i]; i++) {
      if (strcmp(group->gr_mem[i], user) != 0) continue;
      if (count < *n) list[count] = group->gr_gid;
      count++;
      break;
    }
  }
  restart(&all);
  free(all.line);
  i = count > *n ? -1 : count;
  *n = count;
  return i;
}

int initgroups(const char *user, gid_t first)
{
  gid_t list[256];
  int n = 256;
  getgrouplist(user, first, list, &n);
  return setgroups(n < 256 ? n : 256, list);
}

/* Without any record of who is connected, the user is the one of the process. */
char *getlogin(void)
{
  struct passwd *user = getpwuid(getuid());
  return user ? user->pw_name : 0;
}

int getlogin_r(char *to, size_t size)
{
  char *name = getlogin();
  if (!name) return ENOENT;
  if (strlen(name) >= size) return ERANGE;
  strcpy(to, name);
  return 0;
}
