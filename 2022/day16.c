#include "../aoc.h"

// turn 2 char key, like FT into 10 bit key
// A=1 ... Z=26
#define KEY(s) ((((s).data[0]-63)<<5) + ((s).data[1]-63))

// turn key into 2 chars comma separated
#define KEY_FMT "%s%s"
#define KEY_CH(k) (63+((k)>>5)), (63+((k)&0b11111))


typedef struct Valve {
  int idx; // index for openness bitset
  u16 tunnels[5]; //indexes to tunnels, 0 means no
  int flow;
} Valve;

Valve v[1024]; // all possible valves with key
int idx;
Valve *by_id[60];

u16 AA;

void parse(str lines) {
  bzero(v, 1024*sizeof(Valve));
  str line;
  idx = 0;
  while (str_each_line(&lines, &line)) {
    long flow;
    str key, tunnels;
    if (!str_scan("Valve %s has flow rate=%ld; %*", line, &key,
                  &flow, &tunnels))
      goto badline;
    u16 k = KEY(key);
    //printf("(IDX:%d) got %.*s (%d => %c%c) with flow %ld\n", idx, 2, key.data, k, KEY_CH(k),
    //flow);
    v[k] = (Valve){.idx = idx, .flow = flow, .tunnels={0}};

    tunnels = str_ltrim(str_drop(tunnels, 22));
    int t=0;
    while (tunnels.len) {
      v[k].tunnels[t] = KEY(tunnels);
      //printf(" -> tunnel to %c%c\n", KEY_CH(v[k].tunnels[t]));
      tunnels = str_ltrim(str_drop(tunnels, 3)); // drop key and comma
      t++;
    }
    if (k == KEY(cstr("AA"))) // save AA idx
      AA = idx;

    by_id[idx] = &v[k];
    idx++;
  }
  return;
badline:
  fprintf(stderr, "Bad line: %.*s\n", (int)line.len, line.data);
  exit(1);
}

u16 dist[60 * 60];

void build() {
  // build distance map from any given valve to another in minutes
  // set initial weights to big
  // and direct ones to 1
  for(int i=0;i<60*60;i++) dist[i] = 9999;

  for (int i = 0; i < idx; i++) {
    for (int t = 0; t < 5; t++) {
      u16 to = by_id[i]->tunnels[t];
      if (to) {
        u16 j = v[to].idx;
        dist[i*60+j] = 1;
      }
    }
  }

  for (int k = 0; k < idx; k++) {
    for (int i = 0; i < idx; i++) {
      for (int j = 0; j < idx; j++) {
        int new_dist = dist[i*60+k] + dist[k*60+j];
        if (new_dist < dist[i * 60 + j]) {
          dist[i*60+j] = new_dist;
        }
      }
    }
  }
}

// #define IS_OPEN(k) (open & ((u64)1 << v[(k)].idx))
#define IS_OPEN(open,k) ( ((open) >> k) & 1 )
#define OPEN(open,k) ((open) | ((u64)1 << k))

void traverse(int minutes, u16 at, u64 open, int released, int *most) {
  if (released > *most)
    *most = released;

  // no time to open a valve that would affect score
  if (minutes < 2)
    return;

  // go to any unopened valve that has flow we have time for
  for (int i = 0; i < idx; i++) {
    if (i != at && !IS_OPEN(open,i) && by_id[i]->flow) {
      int d = dist[at * 60 + i];
      //printf("%d => %d,  have time? %d > %d ? %d\n", at, i, d, minutes, minutes> d+1);
      if (minutes > d + 1) {
        int new_minutes = minutes - d - 1;
        traverse(new_minutes, i, OPEN(open,i), released + new_minutes * by_id[i]->flow, most);
      }
    }
  }
}

// state for each minute, having elf and elephant
typedef struct st {
  u64 open;
  int released; // total pressure released;
  u8 minutes0; // minutes at for elf
  u8 minutes1; // minutes for elephant
  u8 e0; // first actor (elf) valve index
  u8 e1; // second actor (elephant) valve index
} st;

#define CAN_OPEN(st, idx) (by_id[(idx)]->flow && !(((st).open >> (idx)) & 1))

// traverse with elephant, at encodes both elf and elephant indexes
int traverse2(st initial) {
  queue q = initq(st);
  enq(q, initial);

  int most = 0;
  while (q.size) {
    st at = deq(q, st);
    if (at.released > most) {
      //printf("new max: %d\n", at.released);
      most = at.released;
    }
    // if we still have time to open a valve that would affect score
    if (at.minutes0 > 1 || at.minutes1 > 1) {

      // try any open valve
      for (int v0 = 0; v0 < idx; v0++) {
        // elf opens this one next if they can
        if (v0 != at.e0 && !IS_OPEN(at.open, v0) && by_id[v0]->flow) {
          int d = dist[at.e0 * 60 + v0];
          if (d+1 < at.minutes0) {
            //printf("elf opens %d\n", v0);
            st at1 = at;
            at1.open = OPEN(at1.open, v0);
            at1.e0 = v0;
            at1.minutes0 = at.minutes0 - d - 1;
            at1.released += at1.minutes0 * by_id[v0]->flow;
            enq(q, at1);
            // elephant opens as well
            for (int v1 = 0; v1 < idx; v1++) {
              if (v1 != v0 && v1 != at.e1 && !IS_OPEN(at1.open, v1) &&
                  by_id[v1]->flow) {
                int d = dist[at.e1 * 60 + v1];
                if (d+1 < at.minutes1) {
                  //printf("elephant opens %d\n", v1);
                  st at2 = at1;
                  at2.open = OPEN(at2.open, v1);
                  at2.e1 = v1;
                  at2.minutes1 = at.minutes1 - d - 1;
                  at2.released += at2.minutes1 * by_id[v1]->flow;
                  enq(q, at2);
                }
              }
            }
          }
        }
      }
    }
  }
  return most;
}


void day16(Day *day) {
  parse(day->input);
  int most = 0;
  build();
  traverse(30, AA, 0, 0, &most);
  PART1(most);
  PART2(traverse2((st){.e0=AA, .e1=AA, .minutes0=26, .minutes1=26}));
}
