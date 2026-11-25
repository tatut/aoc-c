#include "../aoc.h"

#include "raylib.h"

typedef struct Line {
  Vector2 start, end;
} Line;

#define MAX_ROCK_LINES 1024
Line rock_lines[MAX_ROCK_LINES];
int last_rock_line = 0;

Vector2 parse_vec2(str *in) {
  long x = str_to_long_rest(*in, in);
  *in = str_drop(*in, 1);
  long y = str_to_long_rest(*in, in);
  *in = str_ltrim(*in);
  return (Vector2){.x = x, .y = y};
}

void parse(str lines) {
  last_rock_line = 0;
  str line;
  while (str_each_line(&lines, &line)) {
    Vector2 start, end;
    start = parse_vec2(&line);
    while (line.len) {
      // remove the "->" and ws
      if(!str_startswith(line, str_constant("-> "))) goto badline;
      line = str_drop(line, 3);
      end = parse_vec2(&line);
      rock_lines[last_rock_line++] = (Line){.start = start, .end = end};
      start = end;
    }
  }

  return;
badline:
  fprintf(stderr, "Bad line: %.*s\n", (int)line.len, line.data);
}

#define W 1000
#define H 1000
u8 *bg; // background 0= empty, 1=rock, 2= settled sand

#define AT(x, y) bg[(y) * W + (x)]
#define SET(x, y, t) AT(x, y) = (t)

void day14(Day *day) {
  parse(day->input);
  Camera2D cam = (Camera2D){
      .target = {.x = 500, .y = 0}, .zoom = 3.0, .offset = {.x = 250, .y = 0}};
  bg = calloc(1000 * 1000, 1);

  int maxy=0;
  for (int i = 0; i < last_rock_line; i++) {
    Line l = rock_lines[i];
    int x1 = l.start.x;
    int y1 = l.start.y;
    int x2 = l.end.x;
    int y2 = l.end.y;
    if (y1 > maxy)
      maxy = y1;
    if (y2 > maxy)
      maxy = y2;
    while (x1 != x2 || y1 != y2) {
      SET(x1, y1, 1);
      if (x1 < x2)
        x1++;
      else if (x1 > x2)
        x1--;
      if (y1 < y2)
        y1++;
      else if (y1 > y2)
        y1--;
    }
    SET(x2,y2,1);
  }

  // SetTargetFPS(5);
  //  update 1 sand
  int sx = 500, sy = 0;
  long settled = 0;
  bool p1 = false, p2 = false;
  int r=0;
  while (!p1 || !p2) {
    r++;
    if (day->vis && r%1000 == 0) { // render every thousandth frame
      BeginDrawing();
      BeginMode2D(cam);
      ClearBackground(RAYWHITE);
    }
    // update sand pos
    if (!p1 && sy > maxy) {
      // done, sand out of bounds
      PART1(settled);
      p1 = true;
      sx = 500;
      sy = 0;
    } else {
      u8 below = AT(sx, sy + 1);
      if(sy+1 == maxy+2) below=1;
      if (!below) {
        sy++;
      } else {
        // something below, try to move left or right
        if (!AT(sx - 1, sy + 1) && sy+1 != maxy+2) {
          sx--;
          sy++;
        } else if (!AT(sx + 1, sy + 1) && sy+1 != maxy+2) {
          sx++;
          sy++;
        } else {
          // settle this and spawn a new
          if (sx == 500 && sy == 0) {
            // settled at spawn point, p2 is done
            p2 = true;
            PART2(settled+1);
          }
          SET(sx, sy, 2);
          sx = 500;
          sy = 0;
          if(sy < 0) sy = 0;
          settled++;
        }

      }
    }

    if(day->vis && r%1000 == 0) {
      for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
          u8 at = AT(x, y);
          if (at) {
            DrawPixel(x,y, at == 1 ? BLACK : GRAY);
          }
        }
      }
      DrawPixel(sx,sy, RED);
      EndMode2D();
      EndDrawing();
    }
  }

}
