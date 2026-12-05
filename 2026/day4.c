#include "../aoc.h"

bool match(char a, char b) { return (a == '?' || b == '?' || a == b); }

long shortest_pattern(str input) {
  for (int len = 1; len <= input.len - 1; len++) {
    int positions = input.len / len;
    char check[input.len];
    memcpy(check, input.data, input.len);
    bool found = true;
    for (int j = 1; j <= positions; j++) {
      for(int i=0;i<input.len;i++) {
        int idx = i % len;
        char ch = str_char_at(input, i);
        if (!match(check[idx], ch)) {
          found = false;
          goto next;
        }
        if(ch != '?') check[idx] = ch; // found concrete char to check against
      }
    next:
      if (found) {
        return len;
      }
    }
  }
  return input.len; // no repeating pattern found, so shortest is input len
}

void day4(Day *day) {
  long part1 = 0;
  str lines = day->input, line;
  str combined = {0};
  while (str_each_line(&lines, &line)) {
    combined = str_concat(combined,line);
    long pat = shortest_pattern(line);
    part1 += pat;
  }
  PART1(part1);
  PART2(shortest_pattern(combined));


}
