#include "t.h"
static volatile int one = 1, zero = 0;
static int a1(int x) {
  switch (x) {
  case 1: goto in;
  case 2:
    return 5;
    if (one) {
    in:
      x = 9;
    }
    x++;
    break;
  }
  return x;
}
static int a2(int x) {
  if (x) goto in;
  return 0;
  if (zero) {
    x = 3;
  } else {
  in:
    x = 7;
  }
  x++;
  return x;
}
static int a3(int x) {
  if (x) goto in;
  return 0;
  switch (x) {
  case 0: x = 1; break;
  case 1:
  in:
    x = 20;
  }
  x++;
  return x;
}
static int a4(int x) {
  if (x) goto in;
  return 0;
  if (1) {
  in:
    x = 7;
  } else x = 2;
  x++;
  return x;
}
static int a5(int x) {
  if (x) goto in;
  return 0;
  {
    {
    in:
      x = 7;
    }
    x++;
  }
  return x;
}
static int b1(int x) {
  int y = x ? ({
    if (x > 5) return 100;
    x + 1;
  })
            : 3;
  return y * 2;
}
static int b2(int x) {
  int y = x ? ({
    return 100;
    0;
  })
            : 3;
  return y * 2;
}
static int b3(int x) {
  x && ({
    return 100;
    1;
  });
  return x + 2;
}
static int b4(int x) {
  x || ({
    return 100;
    1;
  });
  return x + 2;
}
static int b5(int x) {
  int y = x ? 3 : ({
    goto out;
    0;
  });
  return y * 2;
out:
  return -1;
}
static int b6(int x) {
  if (x && ({
        return 100;
        1;
      }))
    x = 5;
  return x + 2;
}
static int b7(int x) {
  if (x || ({
        return 100;
        1;
      }))
    x = 5;
  return x + 2;
}
static int b8(int x) {
  do {
    if (x == 3) continue;
    x++;
    break;
  } while (x++ < 10);
  return x;
}
static int c1(int x) {
  while (x ? ({
    if (x == 4) return 44;
    1;
  })
           : 0)
    x--;
  return x;
}
static int c2(int x) {
  return 1 ? x : ({
    return 9;
    1;
  });
}
static int c3(int x) {
  int y = 0 ? ({
    return 9;
    1;
  })
            : x;
  y++;
  return y;
}
static int c4(int x) {
  int y = 1 ? x : ({
    return 9;
    1;
  });
  y++;
  return y;
}
static int c5(int x) {
  0 && ({
    return 9;
    1;
  });
  x++;
  1 || ({
    return 9;
    1;
  });
  x++;
  return x;
}
static int c6(int x) {
  1 && ({
    if (x) return 9;
    1;
  });
  x++;
  return x;
}
static int c7(int x) {
  return 5;
  {
    extern int zz;
    if (x) return zz;
  }
}
static int c8(int x) {
  x = x ? ({
    switch (x) {
    case 1: return 1;
    default: return 2;
    }
    0;
  })
        : 3;
  return x + 1;
}
int main(void) {
  int i;
  for (i = 0; i < 5; i++) {
    P(a1(i));
    P(a2(i));
    P(a3(i));
    P(a4(i));
    P(a5(i));
    P(b1(i));
    P(b2(i));
    P(b3(i));
    P(b4(i));
    P(b5(i));
    P(b6(i));
    P(b7(i));
    P(b8(i));
    P(c1(i));
    P(c2(i));
    P(c3(i));
    P(c4(i));
    P(c5(i));
    P(c6(i));
    P(c8(i));
  }
  return 0;
}
