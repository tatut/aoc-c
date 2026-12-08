#include "../aoc.h"

str seed = {0};
long start = 0;
long len = 0;

void parse(str lines) {
  str line;
  str_each_line(&lines, &seed);
  seed = str_drop(seed, 6);
  str_each_line(&lines, &line);
  line = str_drop(line, 16); // "Password start: "
  start = str_to_long(line);
  lines = str_trim(str_drop(lines, 17)); // "Password length: "
  printf("lines is: %.*s\n", (int)lines.len, lines.data);
  len = str_to_long(lines);
  printf("Got: '%.*s', start: %ld, len: %ld\n", (int)seed.len, seed.data, start ,len);
}

// start index of step S: S*(S-1)/2

u64 step_of(u64 index) {
  u64 len = seed.len;
  u64 step = 1;
  // naively just iterate, could binary search, but this is fast enough
  while(len+step < index) {
    len += step;
    step++;
  }
  return step+1;
}

char char_at(u64 index) {
  u64 index_orig = index;
  u64 step = step_of(index-1);

  while(step) {
    u64 len = seed.len + step*(step-1)/2;
    if(index > len) index = len+2*step-index;
    step--;
  }
  return str_char_at(seed, index-1);
}

void day8(Day *day){
  parse(day->input);
  char pw[256] = {0};

  for(u64 i=0;i<len;i++) {
    pw[i] = char_at(i+start);
  }
  set_str_answer(&day->part1, (str){.data=pw, .len=len});

  start += 100000000000000;
  for(u64 i=0;i<len;i++) {
    pw[i] = char_at(i+start);
  }
  set_str_answer(&day->part2, (str){.data=pw, .len=len});

}
