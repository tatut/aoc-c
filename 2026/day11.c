#include "../aoc.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "../stb_ds.h"


// either acc += val, or acc = val - acc
typedef enum instype { ACC_PLUS_VAL, VAL_MINUS_ACC } instype;
typedef enum condtype { NONE, GT, LT } condtype;

typedef struct instr {
  long double val, arg; // add value and condition arg
  instype type;
  condtype cond;
} instr;

#define MAX_INS 200
instr ins[MAX_INS];
int last_ins;

void parse(str lines) {
  str line, line_orig;
  last_ins = 0;
  while(str_each_line(&lines, &line)) {
    line_orig = line;
    instr in = {0};
    line = str_drop(line, 6);
    int ifpos = str_find(line, cstr(" if acc "));
    str cond = {0};
    if(ifpos != -1) {
      cond = str_drop(line, ifpos+8);
      line = str_take(line, ifpos);
      switch(str_char_at(cond, 0)) {
      case '<': in.cond = LT; break;
      case '>': in.cond = GT; break;
      default: goto badline;
      }
      cond = str_drop(cond, 2);
      in.arg = str_to_long(cond);
    }
    if(str_startswith(line, cstr("acc + "))) {
      // acc = acc +/- val
      in.type = ACC_PLUS_VAL;
      line = str_drop(line, 6);
      in.val = str_to_long(line);
    } else {
      // acc = val - acc
      in.type = VAL_MINUS_ACC;
      in.val = str_to_long_rest(line, &line);
    }
    ins[last_ins++] = in;
  }
  return;
 badline:
  fprintf(stderr, "Bad line: %.*s\n", (int)line_orig.len, line_orig.data);
}

i64 eval_ins(instr in, i64 acc) {
  if(in.cond == LT && acc >= in.arg) return acc;
  if(in.cond == GT && acc <= in.arg) return acc;
  if(in.type == ACC_PLUS_VAL)
    return acc + in.val;
  else
    return in.val - acc;
}

i64 eval(i64 acc) {
  for(int i=0;i<last_ins;i++) {
    instr in = ins[i];
    acc = eval_ins(in, acc);
  }
  return acc;
}

typedef struct range {
  long double lo, hi;
} range;

typedef struct range_count {
  range key;
  i64 value;
} range_count;

#define MAX_RANGES 1<<10

#define ADD(ht, key, val) do { int _idx=hmgeti(ht,key); if(_idx == -1) { hmput(ht,key,val);} else { ht[_idx].value += val; }} while(false)

i64 count2026() {

  range_count *r = NULL;
  range init = (range){.lo = -INFINITY, .hi = INFINITY};
  hmput(r, init, 1);

  for(int i=0; i<last_ins; i++) {
    instr in = ins[i];

    // when condition, split ranges into matching/non_matching
    // end of the pass evaluate
    range_count *matching = NULL, *non_matching = NULL;
    if(in.cond == NONE) {
      matching = r;
    } else {
      for(int j=0;j<hmlen(r);j++) {
        // go through all current ranges and split by condition
        range_count old = r[j];
        range n = old.key;

        if(in.cond == LT) {
          if(n.lo >= in.arg) {
            // whole range is after
            ADD(non_matching, old.key, old.value);
          } else if(n.hi < in.arg) {
            // whole range is before
            ADD(matching, old.key, old.value);
          } else {
            // split the range
            range before = (range){n.lo, in.arg-1};
            ADD(matching, before, old.value);
            range after = (range){in.arg, n.hi};
            ADD(non_matching, after, old.value);
          }
        } else if(in.cond == GT) {
          if(n.hi <= in.arg) {
            // whole range is before
            ADD(non_matching, old.key, old.value);
          } else if(n.lo > in.arg) {
            // whole range is after
            ADD(matching, old.key, old.value);
          } else {
            // split the range
            range after = (range){in.arg+1, n.hi};
            ADD(matching, after, old.value);
            range before = (range){n.lo, in.arg};
            ADD(non_matching, before, old.value);
          }
        }
      }
      hmfree(r);
    }

    // evaluate the instruction add for all matching
    r = NULL;
    for(int j=0;j<hmlen(matching);j++) {
      range_count rc = matching[j];
      range key;
      if(in.type == ACC_PLUS_VAL) {
        key = (range){.lo = rc.key.lo + in.val, .hi = rc.key.hi + in.val};
      } else {
        key = (range){.lo = in.val - rc.key.hi, .hi = in.val - rc.key.lo};
      }
      hmput(r, key, rc.value);
    }

    // add non-matching
    for(int j=0;j<hmlen(non_matching);j++) {
      range_count rc = non_matching[j];
      ADD(r, rc.key, rc.value);
    }
    if(matching) hmfree(matching);
    if(non_matching) hmfree(non_matching);

  }

  i64 count = 0;
  for(int i=0;i<hmlen(r);i++) {
    range_count rc = r[i];
    if(rc.key.lo <= 2026 && rc.key.hi >= 2026)
      count += rc.value;
  }
  return count;
}

void day11(Day *day){
  parse(day->input);
  PART1((long)eval(2026));
  PART2((long)count2026());
}
