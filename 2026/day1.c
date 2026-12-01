#include "../aoc.h"

typedef struct gift {
  long id;
  long count;
} gift;

CMP_FN(cmp_count_asc, gift, count);

void day1(Day *day) {
  str lines = day->input, line;
  gift gifts[1000] = {0};

  while (str_each_line(&lines, &line)) {
    long id = str_to_long(line);
    gifts[id].id = id;
    gifts[id].count += 1;
  }
  qsort(gifts, 1000, sizeof(gift), cmp_count_asc);
  PART1(gifts[997].id * gifts[998].id * gifts[999].id);

  int i = 0;
  while(gifts[i].count == 0) i++;
  PART2(gifts[i].id * gifts[i+1].id * gifts[i+2].id);
}
