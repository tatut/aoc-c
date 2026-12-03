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

#define TREE(g, x, y)                                                          \
  (((y) < 0 || (y) >= (g).h || (x) < 0 || (x) >= (g).w)                        \
       ? 0                                                                     \
       : ((g).data[(y) * ((g).w + 1) + (x)]) == '#')

void day3(Day *day) {
  int w = 0;
  while(str_char_at(day->input, w) != '\n') w++;

  grid g = {.data = day->input.data, .w = w, .h = (day->input.len / (w + 1))};

  pos *trees = calloc(g.w * g.h, sizeof(pos));
  int last_tree = 0;

  long squares = 0, rotated = 0;
  for (int y = 0; y < g.h; y++) {
    for (int x = 0; x < g.w; x++) {
      if (TREE(g, x, y)) trees[last_tree++] = (pos){.x=x, .y=y};
    }
  }

  // check each tree with every other tree after it
  // if they form a squares first 2 corners
  // the trees are in order (yx) so we can only check trees after it
  // and only check the left side point as the start corner

  for (int a = 0; a < last_tree; a++) {
    for (int b = a + 1; b < last_tree; b++) {
      if (trees[a].x >= trees[b].x) continue;
      // a & b are the two corners, check if c & d points are trees
      int dy = trees[b].y - trees[a].y;
      int dx = trees[b].x - trees[a].x;
      if (TREE(g, trees[a].x - dy, trees[a].y + dx) &&
          TREE(g, trees[b].x - dy, trees[b].y + dx)) {
        if(dy == 0) squares++;
        else rotated++;
      }
    }
  }
  PART1(squares);
  PART2(squares+rotated);
}
