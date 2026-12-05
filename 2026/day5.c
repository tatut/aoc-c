#include "../aoc.h"
#include <ctype.h>

typedef enum btype { APPEND, MUL, DIV, REPLACE, OCT, BKSP }
btype;

typedef struct btn {
  btype t;
  u8 v1, v2; // v2 used only by replace
} btn;

long oct(long dec) {
  if(!dec) return 0;
  return oct(dec/8) * 10 + (dec % 8);
}

long replace(long in, long from, long to) {
  long out = 0;
  if (in >= 10) {
    out = replace(in / 10, from, to);
    out = out * 10;
  }
  if (in % 10 == from)
    out += to;
  else
    out += in % 10;

  return out;
}

long eval(long in, btn b) {
  long out;
  // printf("%ld ", in);
  switch (b.t) {
  case APPEND:
    //  printf("append %c", b.v1);
    out = (in * 10) + (b.v1 - '0');
    break;
  case MUL:
    //  printf("mul %c", b.v1);
    out = in * (b.v1 - '0');
    break;
  case DIV:
    //  printf("div %c", b.v1);
    out = in / (b.v1 - '0');
    break;
  case REPLACE:
    //  printf("replace %c->%c", b.v1, b.v2);
    out = replace(in, b.v1-'0', b.v2-'0');
    break;
  case OCT: {
    // printf("oct");
    out = oct(in);
    break;
  }
  case BKSP:
    //  printf("bksp");
    out = in / 10;
    break;
  }

  // printf(" => %ld\n", out);
  return out;
}

int compare_long(const void *aptr, const void *bptr) {
  long a = *(long *)aptr;
  long b = *(long *)bptr;
  if (a < b)
    return -1;
  if (a > b)
    return 1;
  return 0;
}

void pr(btn b) {
  printf("[");
  switch (b.t) {
  case MUL:
    printf("*%c", b.v1);
    break;
  case DIV:
    printf("/%c", b.v1);
    break;
  case REPLACE:
    printf("%c->%c", b.v1, b.v2);
    break;
  case OCT:
    printf("oct");
    break;
  case APPEND:
    printf("%c", b.v1);
    break;
  case BKSP:
    printf("bksp");
    break;
  }
  printf("]");
}

#define NUMS 1000
long reach3(btn *b, int btns) {
  long *nums = calloc(NUMS, sizeof(long));
  int idx = 0;
#define ADD(n) nums[idx++] = (n)
  for (int i = 0; i < btns; i++) {
    long v1 = eval(0, b[i]);
    ADD(v1);
    for (int j = 0; j < btns; j++) {
      long v2 = eval(v1, b[j]);
      ADD(v2);
      for (int k = 0; k < btns; k++) {
        long v3 = eval(v2, b[k]);
        ADD(v3);
      }
    }
  }

  qsort(nums, idx, sizeof(long), compare_long);
  long total = 0;
  long last = -1;
  long unique = 0;
  for (int i = 0; i < idx; i++) {
    if (nums[i] != last) {
      total += nums[i];
      unique++;
    }
    last = nums[i];
  }
  free(nums);
  return total;
}

long reach_any(btn *b, int btns) {
  bool *seen = calloc(10000, sizeof(bool));
  // try to reach any number between 0-9999
  // enqueue states to try
  queue q = initq(long);
  seen[0] = 1;
  long zero = 0;
  enq(q, zero);
  while (q.size) {
    long state = deq(q, long);
    for (int i = 0; i < btns; i++) {
      long v = eval(state, b[i]);
      if (v <= 9999) {
        if (!seen[v]) {
          seen[v] = 1;
          enq(q, v);
        }
      }
    }
  }
  long total = 0;
  for (long i = 0; i < 10000; i++) {
    if (seen[i])
      total += i;
  }
  free(seen);
  freeq(&q);
  return total;
}

void day5(Day *day) {
  str input = day->input;

  btn b[16];
  int idx = 0;

  while (input.len) {
    input = str_drop(input, 1); // drop '['
    str button;
    str_splitat_all(input, "]", &button, &input);
    char ch = str_char_at(button, 0);
    if (isdigit(ch)) {
      if (button.len == 4) {
        // replace
        b[idx++] = (btn){.t = REPLACE,
                         .v1 = str_char_at(button, 0),
                         .v2 = str_char_at(button, 3)};
      } else {
        b[idx++] = (btn){.t = APPEND, .v1=str_char_at(button,0)};
      }
    } else if (ch == '/') {
      b[idx++] = (btn){.t = DIV, .v1 = str_char_at(button,1)};
    } else if (ch == '*') {
      b[idx++] = (btn){.t = MUL, .v1 = str_char_at(button,1)};
    } else if(str_eq(button, cstr("bksp"))) {
      b[idx++] = (btn){.t = BKSP};
    } else if (str_eq(button, cstr("oct"))) {
      b[idx++] = (btn){.t = OCT};
    }
    input = str_trim(input);
  }

  PART1(reach3(b, idx));
  PART2(reach_any(b,idx));
}
