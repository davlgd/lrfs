/* Statements: loops, switch, goto, conditions, blocks. */
int printf(const char *, ...);
static int calls;
static int said(int v) { calls = calls * 10 + v; return v; }

static int choose(long v)
{
  switch (v) {
  case -1: return 1;
  case 0:
  case 1: v += 10; break;
  case 5: case 6: case 7: case 8: case 9: return 59;
  default: v = 100; break;
  case 0x100000000: v = 7; break;
  case 3: { int k = 5; v = k; }
    /* falls */
  case 4: v++;
  }
  return v;
}
static int small(unsigned char c) { switch (c) { case 255: return 1; case 'a': case 'q': return 2; } return 3; }
static int positive(unsigned u) { switch (u) { case 0: return 1; case 4294967295: return 2; case 0x80000003: return 3; } return 4; }

static void copy(char *to, char *from, int count)      /* jumps into a loop */
{
  int n = (count + 3) / 4;
  switch (count % 4) {
  case 0: do { *to++ = *from++;
  case 3: *to++ = *from++;
  case 2: *to++ = *from++;
  case 1: *to++ = *from++;
    } while (--n > 0);
  }
}

static int search(int wanted)
{
  int i, j;
  for (i = 0; i < 10; i++)
    for (j = 0; j < 10; j++)
      if (i * j == wanted) goto found;
  return -1;
found:
  return i * 100 + j;
}

typedef int number;
int main(void)
{
  int i, j, n = 0;
  char buffer[12] = { 0 };
  for (i = -2; i < 12; i++) printf("%d ", choose(i));
  printf("%d %d %d %d\n", choose(0x100000000), choose(0x100000001), small(-1), small('q'));
  printf("%d %d %d %d\n", positive(0), positive(-1), positive(0x80000003), positive(6));
  copy(buffer, "hello world", 11); printf("%s\n", buffer);
  printf("%d %d %d\n", search(42), search(97), search(0));
  for (i = 0; ; i++) { if (i == 3) continue; if (i > 6) break; switch (i) { case 5: continue; case 6: break; } n = n * 10 + i; }
  printf("%d %d\n", n, i);
  i = 5; while (i --> 0) { if (i == 2) continue; n ^= i << i; } printf("%d\n", n);
  i = 0; do { if (++i == 4) continue; n += i; } while (i < 8); printf("%d\n", n);
  { int k, m; for (k = 0, m = 9; k < m; k++, m--) n += k * m; } printf("%d\n", n);
  n = (said(1) && said(0) && said(2)) || said(3) ? said(4) : said(5); printf("%d %d\n", n, calls); calls = 0;
  n = !said(0) && (said(2), said(0)) | said(6); printf("%d %d\n", n, calls);
  if (n) if (n > 5) printf("a\n"); else printf("b\n");
  n = 3; { int n = 4; { int n = 5; printf("%d ", n); } printf("%d ", n); } printf("%d\n", n);
  { number number = 6; printf("%d\n", number); }
  j = 0; again: if (j < 3) { printf("j%d ", j++); goto again; } printf("\n");
  n = 5; n = n > 3 ? n < 4 ? 1 : 2 : 3; printf("%d\n", n);
  for (i = 0; i < 3; i++) { int fresh[2] = { i }; fresh[1] += fresh[0]; printf("%d ", fresh[1]); } printf("\n");
  ; ; { }
  switch (4) { int unused; default: printf("default\n"); }
  while (0) lonely: printf("jumped\n"), n = 77;
  if (n != 77) goto lonely;
  return n;
}
