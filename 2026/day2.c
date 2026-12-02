#include "../aoc.h"

char *pattern = "roygbv";

long dist(char from, char to) {
  if(from == to) return 6;
  long t=0;
  char *at = pattern;
  while(*at != from) at++;
  while(*at != to) {
    t++;
    at++;
    if(!*at) at = pattern;
  }
  return t;
}

char prev(char at) {
  switch (at) {
  case 'r': return 'v';
  case 'o': return 'r';
  case 'y': return 'o';
  case 'g': return 'y';
  case 'b': return 'g';
  case 'v': return 'b';
  }
  fprintf(stderr, "no such waypoing '%c'\n", at);
  exit(1);
}

void day2(Day *day) {
  str program = str_trim(day->input);

  long traveled = 0;
  char at = 'r';
  while (program.len) {
    char to = str_char_at(program, 0);
    program = str_drop(program, 1);
    //printf("from %c to %c\n", at, to);
    traveled += dist(at, to);
    at = to;
  }
  PART1(traveled);

  // count all instructions
#define COUNT(ch) count[(ch)-'a']
  long count[26] = {0};
  program = str_trim(day->input);
  long instructions_left = program.len;
  while (program.len) {
    COUNT(str_char_at(program, 0)) += 1;
    program = str_drop(program,1);
  }
  traveled = 0;
  at = 'r';
  while (instructions_left) {
    // take the longest instruction left
    long t = 6;
    char to = at;
    while (!COUNT(to)) {
      to = prev(to);
      t -= 1;
    }
    COUNT(to) -= 1;
    traveled += t;
    at = to;
    instructions_left -= 1;
  }
  PART2(traveled);
}
