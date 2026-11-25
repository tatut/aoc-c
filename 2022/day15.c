#include "../aoc.h"
#include "raylib.h"

typedef struct Sensor {
  long x,y; // sensor pos
  long bx, by; // closest beacon pos
} Sensor;

// range inclusive
typedef struct Range {
  long lo, hi;
  int sensor; // sensor idx to keep track
} Range;

#define MAX_SENSORS 32
int last_sensor;
Sensor sensors[MAX_SENSORS];

void parse(str lines) {
  last_sensor = 0;
  str line;
  while(str_each_line(&lines, &line)) {
    long x,y,cx,cy;
    if (!str_scan("Sensor at x=%ld, y=%ld: closest beacon is at x=%ld, y=%ld",
                  line, &x, &y, &cx, &cy))
      goto badline;
    sensors[last_sensor++] =
        (Sensor){.x = x, .y = y, .bx = cx, .by = cy};
  }

  return;
 badline:
  fprintf(stderr, "Bad line: %.*s\n", (int)line.len, line.data);
}

long dist(long x1, long y1, long x2, long y2) {
  return labs(x1-x2)+labs(y1-y2);
}

bool no_beacon_possible(Sensor s, long check_y, Range *out) {
  long d = dist(s.x, s.y, s.bx, s.by);
  //if(d < dist(s.x,s.y,s.x,check_y)) return false; // doesn't reach check_y
  // set range of hi/lo values that can't contain a beacon on line y
  // if there is no such range, return false

  Range r;
  long dx = labs(s.x - s.bx);
  long dy = labs(s.y - s.by);

  long xlen = d - labs(s.y - check_y);
  r.lo = s.x - xlen;
  r.hi = s.x + xlen;

  *out = r;
  return true;
}

int compare(const void *aptr, const void *bptr) {
  Range *a = (Range *)aptr;
  Range *b = (Range *)bptr;
  if (a->lo < b->lo)
    return -1;
  else if (a->lo > b->lo)
    return 1;
  else
    return 0;
}

void day15(Day *day) {
  parse(day->input);

  long row = day->example ? 10 : 2000000;
  Range ranges[MAX_SENSORS];
  int idx = 0;
  for (int i = 0; i < last_sensor; i++) {
    if (no_beacon_possible(sensors[i], row, &ranges[idx])) {
      ranges[idx].sensor = i;
      idx++;
    }
  }

  long minx = 99999999, maxx = -999999999;
  for (int i = 0; i < last_sensor; i++) {
    long d = dist(sensors[i].x, sensors[i].y, sensors[i].bx, sensors[i].by);
    long x = sensors[i].x - d;
    if (x < minx)
      minx = x;
    x = sensors[i].x + d;
    if (x > maxx)
      maxx = x;
  }

  long impossible = 0;
  for (long x = minx; x <= maxx; x++) {
    for (int i = 0; i < last_sensor; i++) {
      if (x == sensors[i].bx && row == sensors[i].by)
        continue;
      if (dist(x, row, sensors[i].x, sensors[i].y) <=
          dist(sensors[i].x, sensors[i].y, sensors[i].bx, sensors[i].by)) {
        impossible++;
        break;
      }
    }
  }
  PART1(impossible); // 4424278

  // part2, skip any sensors for this row, if we find a place
  // also check if isn't closest to some sensor
  for (long y = 0; y <= 4000000; y++) {
    long x = 0;
    while (x <= 4000000) {
      // if we are inside any of the sensors, move after it's hi end
      for (int i = 0; i < last_sensor; i++) {
        Range r;
        if (no_beacon_possible(sensors[i], y, &r)) {
          if(x >= r.lo && x <= r.hi) {
            x = r.hi + 1;
            continue;
          }
        }
      }
      if (x <= 4000000) {
        // check position isn't closest to some sensor
        bool valid =true;
        for (int i = 0; i < last_sensor; i++) {
          if (dist(sensors[i].x, sensors[i].y, x, y) <=
              dist(sensors[i].x, sensors[i].y, sensors[i].bx, sensors[i].by)) {
            valid = false;
            break;
          }
        }
        if(valid) {
          PART2(4000000*x+y);
          goto done;
        }
      }
    }
  }
 done:;

}
