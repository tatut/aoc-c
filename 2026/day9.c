#include "../aoc.h"
#include "raylib.h"
#include "../stb_ds.h"
#include <assert.h>
#include <stdio.h>

typedef struct grid {
  int w, h;
  char *data;
  int total; // w*h - obstructions
  int uncertain; // number of uncertains
} grid;

#define IDX(g,x,y) ((y)*((g)->w+1)+(x))
#define AT(g,x,y) (g)->data[(y)*((g)->w+1)+(x)]
#define SET(g,x,y,c) AT(g,x,y) = c

#define for_each(g,body) for(int y=0;y<(g)->h;y++) { for(int x=0;x<(g)->w;x++) { body } }

// each grid position must start with possibilities
// denoted by bit position

// trace type, defined by corners U,L,D,R in low bits
// 0 means blockage

#define NONE 0
#define UD  0b00001010 // |  up&down
#define LR  0b00000101 // -  left&right
#define DR  0b00000110 // F  down&right
#define DL  0b00000011 // 7  down&left
#define UR  0b00001100 // L  up&right
#define UL  0b00001001 // J  up&left
#define ANY 0b00001111 // any corners

u8 types[] = {UD,LR,DR,DL,UR,UL};
const char *type_ch = "|-F7LJ";

u8 count(u8 n) {
  u8 count = 0;
  while (n) {
    n &= (n - 1);
    count++;
  }
  return count;
}

#define U 0b00001000
#define R 0b00000100
#define D 0b00000010
#define L 0b00000001

#define DIRS(u,r,d,l) ((u ? U : 0) + (r ? R : 0) + (d ? D : 0) + (l ? L : 0))

u8 corners(u8 trace) {
  u8 out = 0;
  switch(trace) {

  default: break;
  }
  return out;
}


u8 certain(grid *g, int x, int y) {
  if(x < 0 || x >= g->w || y < 0 || y >= g->h) return 0;
  u8 c = AT(g,x,y);
  if(count(c) != 2) return 0;
  return c;
}

long fill(grid *g) {
  long filled = 0;
  for(int y=0;y<g->h;y++) {
    for(int x=0;x<g->w;x++) {
      u8 at = AT(g,x,y);

      // get certain pieces in every direction  or 0
      u8 up = certain(g,x,y-1), dn = certain(g,x,y+1),
        lt = certain(g,x-1,y), rt = certain(g,x+1,y);

      if(count(at) == 2) continue;
      // determine what's possible here,
      u8 u = at&U, r = at&R, d = at&D, l = at&L;
      // rule: can't connect outside the grid
      if(x == 0) l = 0;
      if(x==g->w-1) r = 0;
      if(y == 0) u = 0;
      if(y==g->h-1) d = 0;

      // rule: can't connect to obstruction
      if(x>0 && !AT(g,x-1,y)) l = 0;
      if(x<g->w-1 && !AT(g,x+1,y)) r = 0;
      if(y>0 && !AT(g,x,y-1)) u = 0;
      if(y<g->h-1 && !AT(g,x,y+1)) d = 0;

      // rule: if l/r or u/d are both certain and connect to this, this a - or |
      if(lt&R && rt&L) {
        u = 0; d = 0; l = 1; r = 1;
      }
      if(up&D && dn&U) {
        r = 0; l = 0; u = 1; d = 1;
      }

      // rule: if previous one is certain and doesn't connect to me, I can't connect to it
      if(lt && !(lt&R))
        l = 0;
      if(up && !(up&D))
        u = 0;

      // rule: if the next one is certain and doesn't connect to me, I can't connect to it
      if(rt && !(rt&L))
        r = 0;
      if(dn && !(dn&U))
        d = 0;

      // rule: corner, if left and down are certain and connect to me: I'm 7
      if(lt&R && dn&U) {
        l = 1; d = 1; r = 0; u = 0;
      }
      // rule: corner, if right and down are certain and connect to me: I'm F
      if(rt&L && dn&U) {
        r = 1; d = 1; l = 0; u = 0;
      }
      // rule: corner, if left and up are certain and connect to me: I'm J
      if(lt&R && up&D) {
        l = 1; u = 1; r = 0; d = 0;
      }
      // rule: corner, if right and up are certain and connect to me: I'm L
      if(rt&L && up&D) {
        r = 1; u = 1; l = 0; d = 0;
      }

      u8 after = DIRS(u,r,d,l);

      if(at != after) {
        SET(g,x,y, DIRS(u,r,d,l));
        filled++;
      }
    }
  }
  return filled;
}

long print_cost(grid *g) {
  long cost = 0;
  for(int y=0;y<g->h;y++) {
    for(int x=0;x<g->w;x++) {
      long pf = 1 + y + 1000*x;
      long c=0;
      //printf("pf: %ld, (%d,%d) = ",pf, x,y);
      switch(AT(g,x,y)) {
      case UD: /*printf("|");*/ c=2; break;
      case LR: /*printf("-");*/ c=3; break;
      case DR: /*printf("F");*/ c=5; break;
      case DL: /*printf("7");*/ c=7; break;
      case UR: /*printf("L");*/ c=11; break;
      case UL: /*printf("J");*/ c=13; break;
      default: /*printf("?");*/ c=0;
      }
      //printf("\n");
      cost += c*pf;
    }
  }
  return cost;
}

#define SZ 21
#define LW 6

typedef struct pos {
  int x, y;
  u8 orig; // the original which contains the possibilities
} pos;

pos dirs[4]={
  {.x = -1, .y =  0, .orig = L},
  {.x =  1, .y =  0, .orig = R},
  {.x =  0, .y = -1, .orig = U},
  {.x =  0, .y =  1, .orig = D}
};

bool bad_path(grid *g, int startx, int starty) {

  // we must consider only paths where the *possible* reachable set is the full set
  //
  static queue q;
  static u8 *visited;
  static u8 visit_id;
  if(!visited) {
    visited = calloc((g->w+1)*g->h, 1);
    visit_id = 0;
    q = initq(pos);
  }
  visit_id++;

  pos s = (pos){.x=startx, .y=starty};
  visited[IDX(g,startx,starty)] = visit_id;

  enq(q, s);

  int total = 0;
  while(q.size) {
    total++;
    pos p = deq(q, pos);
    u8 at = AT(g, p.x, p.y);
    for(int d=0;d<4;d++){
      if(at&dirs[d].orig) {
        pos n = (pos){.x = p.x + dirs[d].x, .y = p.y + dirs[d].y};
        if(n.x < 0 || n.y < 0 || n.x >= g->w || n.y >= g->h) continue;
        if(visited[IDX(g, n.x, n.y)] == visit_id) continue;
        enq(q, n);
        visited[IDX(g, n.x, n.y)] = visit_id;
      }
    }
  }
  return total < g->total;
}

/* check if given type would be valid at (x,y)
 * checks that neighbors it connects to have reciprocal connections
 * and the ones it doesn't connect to don't.
 *
 */
bool valid(grid *g, u8 at, int x, int y) {
#define CHECK(base, D1, D2) if(base && ( ((base&D1) && (!(at&D2))) || (!(base&D1) && at&D2))) goto nope;
  // certain pieces in the filled traces
  u8 up = certain(g,x,y-1), dn = certain(g,x,y+1),
     lt = certain(g,x-1,y), rt = certain(g,x+1,y);

  // check reciprocal connections
  CHECK(up, D, U);
  CHECK(lt, R, L);
  CHECK(rt, L, R);
  CHECK(dn, U, D);
  return true;
 nope:
  return false;
}

typedef struct pcluster { pos p[64]; int size; } pcluster;

bool contains(pcluster *cluster, int x, int y) {
  for(int i=0;i<cluster->size;i++) {
    if(cluster->p[i].x == x && cluster->p[i].y == y) return true;
  }
  return false;
}

void find_cluster(grid *g, int x, int y, pcluster *cluster) {
  if(contains(cluster, x,y)) return;
  if(x < 0 || y < 0 || x >= g->w || y >= g->h) return;
  u8 at = AT(g,x,y);
  if(count(at) <= 2) return;
  cluster->p[cluster->size++] = (pos){.x = x, .y = y, .orig = at};
  find_cluster(g, x-1, y  , cluster);
  find_cluster(g, x+1, y  , cluster);
  find_cluster(g, x  , y-1, cluster);
  find_cluster(g, x  , y+1, cluster);
}

bool solve_cluster(grid *g, pcluster *cluster, int idx) {
  if(idx == cluster->size) {
    // check loop len for each cluster position, if there's no short loops
    //getchar();

    for(int j=0;j<idx;j++) {
      if(bad_path(g, cluster->p[j].x, cluster->p[j].y)) {
        return false;
      }
    }
    return true;
  } else {
    // try each possibility for grid
    int x = cluster->p[idx].x;
    int y = cluster->p[idx].y;
    u8 at = AT(g, x, y);
    for(int t=0;t<6;t++) {
      u8 type = types[t];
      if(/*count(type & at) == 2 &&*/ valid(g, type, x, y)) {
        AT(g, x, y) = type;
        if(true) { //!bad_path(g, x, y)) {
          if(solve_cluster(g, cluster, idx+1)) return true;
        }
        AT(g, x, y) = at;
      }
    }
    return false;
  }
}

bool part2(grid *g) {

  // go to 1st unknown, gather all unknowns connected to that cluster
  // try all possible solutions, so that there are no premature loops
  // and every position has 2 connections

  pcluster cluster = {0};

  for(int y=0; y<g->h;y++) {
    for(int x=0;x<g->w;x++) {
      u8 at = AT(g,x,y);
      if(count(at) <= 2) continue;
      cluster.size = 0;
      find_cluster(g,x,y, &cluster);
      if(!solve_cluster(g, &cluster, 0)) {
        exit(1);
        return false;
      }
    }
  }
  return true;
}

void day9(Day *day){
  int w = 0;
  while(str_char_at(day->input, w) != '\n') w++;

  grid initial = (grid){.data = day->input.data, .w = w, .h = (day->input.len / (w + 1))};
  grid *g = &initial;

  // convert ascii grid into possibilities
  g->total = g->w * g->h;
  for(int y=0;y<g->h;y++) {
    for(int x=0;x<g->w;x++) {
      switch(AT(g,x,y)) {
      case '|': SET(g,x,y, UD); break;
      case '-': SET(g,x,y, LR); break;
      case 'F': SET(g,x,y, DR); break;
      case '7': SET(g,x,y, DL); break;
      case 'L': SET(g,x,y, UR); break;
      case 'J': SET(g,x,y, UL); break;
      case '.': SET(g,x,y, ANY); break;
      case '#': SET(g,x,y, NONE); g->total--; break;
      }
    }
  }

  // fill known ones until we can
  while(fill(g));
  PART1(print_cost(g));

  part2(g);
  PART2(print_cost(g));

}
