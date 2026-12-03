#include "../aoc.h"
#include <stdlib.h>
#include <math.h>

typedef struct grid {
  int w, h;
  char *data;
} grid;

typedef struct pos {
  u8 x; u8 y;
} pos;

#define AT(g, x, y)                                                            \
  (((y) < 0 || (y) >= (g).h || (x) < 0 || (x) >= (g).w)                        \
       ? 0                                                                     \
       : (g).data[(y) * ((g).w + 1) + (x)])

double dist(pos a, pos b) {

  int dx = a.x - b.x;
  int dy = a.y - b.y;
  double d = sqrt(dx * dx + dy * dy);
  //  printf(" dist (%d,%d) - (%d,%d) => %f\n", a.x,a.y,b.x,b.y,d);
  return d;
}

double eq(double a, double b) { return (fabs(a - b) < 0.1); }

void day3(Day *day) {
  int w = 0;
  while(str_char_at(day->input, w) != '\n') w++;

  grid g = {.data = day->input.data, .w = w, .h = (day->input.len / (w + 1))};

  pos *trees = calloc(g.w * g.h, sizeof(pos));
  int last_tree = 0;
  // check each x/y position for a grid aligned square
  long squares = 0, rotated = 0;
  for (int y = 0; y < g.h; y++) {
    for (int x = 0; x < g.w; x++) {
      if (AT(g, x, y) != '#')
        continue;
      trees[last_tree++] = (pos){.x=x, .y=y};
      int xleft = g.w - x;
      int yleft = g.h - y;
      int max_size = yleft < xleft ? yleft : xleft;
      for (int sz = 1; sz <= max_size; sz++) {
        if (AT(g, x + sz, y) == '#' && AT(g, x, y + sz) == '#' &&
            AT(g, x + sz, y + sz) == '#')
          squares++;
      }
    }
  }
  PART1(squares);

  // check each tree with every other tree after it
  // if they form a squares first 2 corners
  // the trees are in order (yx) so we can only check trees after it
  for (int a = 0; a < last_tree; a++) {
    printf("%d/%d\n", a+1, last_tree);
    for (int b = a + 1; b < last_tree; b++) {
      for (int c = a+1; c < last_tree; c++) {
        if(c == b) continue;
        for (int d = a+1; d < last_tree; d++) {
          if(d == c || d == b || d == a) continue;
          pos p1 = trees[a], p2 = trees[b], p3 = trees[c], p4 = trees[d];
          double d = dist(p1, p2);
          if (d != dist(p2, p3))
            continue;
          if (d != dist(p3, p4))
            continue;
          if (d != dist(p4, p1))
            continue;
          if (dist(p1, p3) != dist(p2, p4)) // diagonals same
            continue;
          rotated++;
        }
      }
    }
  }

  PART2((rotated/2));
  // check any dx+dy combo upto
}
