#include "../aoc.h"
#include "../stb_ds.h"
#include <_stdlib.h>

typedef struct pos { int x,y; } pos;

#define MAX_GRID 6
#define MAX_POS 12

typedef struct grid {
  char *data;
  u8 w,h;
  pos robot[MAX_POS]; // robot start sorted by x
  pos shelter[MAX_POS]; // shelted sorted by x
  u8 num_pos;
} grid;

grid grids[MAX_GRID];
int last_grid;

#define IDX(g,x,y) (((g)->w+1)*(y)+(x))
#define AT(g,x,y) (g)->data[((g)->w+1)*(y)+x]
#define SIZE(g) (((g)->w+1)*((g)->h))

void findpos(grid *g) {
  int r=0,s=0;
  for(int x=0;x<g->w;x++) {
    for(int y=0;y<g->h;y++) {
      char at = AT(g,x,y);
      if(at == '@') {
        printf(" r%d: (%d,%d)\n", r, x,y);
        g->robot[r++] = (pos){.x=x,.y=y};
        AT(g,x,y) = '.';
      } else if(at == 'S') {
        printf(" s%d: (%d,%d)\n", s, x, y);
        g->shelter[s++] = (pos){.x=x,.y=y};
      }
    }
  }
  if(r != s) {
    fprintf(stderr, "Different number of shelters and robots! %d != %d\n", s, r);
    exit(1);
  }
  g->num_pos = r;
}

void parse(str in) {
  last_grid = 0;
  while(in.len > 1) {
    char *start = in.data;
    int w = 0, h = 0;
    // find the width from the first line
    while(str_char_at(in, 0) != '\n') {
      in = str_drop(in, 1);
      w++;
    }
    // find the start of the next (either \n\n or \0)
    while(in.len > 1 && !(str_char_at(in, 0) == '\n' && str_char_at(in, 1) == '\n')) {
      if(str_char_at(in,0)=='\n') h++;
      in = str_drop(in, 1);
    }
    grids[last_grid] = (grid){.w = w, .h=h, .data = start};
    printf("grid %d\n", last_grid);
    findpos(&grids[last_grid]);
    last_grid++;
    //printf("got grid, w: %d, h: %d, start:\n%.*s\n\n", w, h, 2*(w+1), start);
    in = str_trim(in);
    //printf("in.len after %ld\n", in.len);
  }

}

bool can_move(void *gptr, int fromx, int fromy, int tox, int toy) {
  grid *g = (grid*)gptr;
  char at = AT(g,tox,toy);
  return (at == '.' || at == 'S');
}

typedef struct rpos {
  pos p[MAX_POS];
} rpos;

typedef struct robots {
  rpos r;
  long moves;
  long score;
} robots;

pos dirs[] = {
  (pos){.x=0,.y=-1},
  (pos){.x=1,.y=0},
  (pos){.x=0,.y=1},
  (pos){.x=-1,.y=0}
};

int cmp_robots(const void *aptr, const void *bptr) {
  robots *a = (robots*)aptr;
  robots *b = (robots*)bptr;

  // order by score
  if(a->score < b->score) return -1;
  else if(a->score > b->score) return 1;

  // order by moves
  if(a->moves < b->moves) return -1;
  else if(a->moves > b->moves) return 1;

  return 0;
}

bool eq_rpos(rpos *a, rpos *b) {
  for(int i=0;i<MAX_POS;i++) {
    if(a->p[i].x != b->p[i].x ||
       a->p[i].y != b->p[i].y) return false;
  }
  return true;
}

bool eq_robots(const void *aptr, const void *bptr) {
  robots *a = (robots*)aptr;
  robots *b = (robots*)bptr;
  if(a->score != b->score) return false;
  return eq_rpos(&a->r, &b->r);
}

long dist(pos a, pos b) {
  return abs(a.x - b.x) + abs(a.y - b.y);
}

long distance_to_shelter(grid *g, int x, int y, int idx) {
  return grid4_shortest_distance(g, g->w, g->h,
                                 x, y,
                                 g->shelter[idx].x, g->shelter[idx].y,
                                 can_move);
}

typedef struct rpos_score {
  rpos key;
  long value;
} rpos_score;


/* precompute robot<->shelter distance
 * for each position.
 */
long *distance_grid(grid *g, int idx) {
  int sz = SIZE(g);
  u8 *visited = calloc(sz,1);
  long *dist = malloc(sz*sizeof(long));
  if(!visited || !dist) {
    fprintf(stderr, "Out of memory ¯\\_(ツ)_/¯\n");
    exit(1);
  }

  // initialize distances to very long
  for(int i=0;i<sz;i++) dist[i] = 99999999;

  queue q = initq(pos);
  pos start = g->shelter[idx];
  pos end = g->robot[idx];
  dist[IDX(g, start.x, start.y)] = 0;
  visited[IDX(g, start.x, start.y)] = 1;
  enq(q, start);

  while(q.size) {
    pos at = deq(q, pos);
    if(at.x != end.x || at.y != end.y) {
      for(int d=0;d<4;d++) {
        pos n = at;
        n.x += dirs[d].x;
        n.y += dirs[d].y;
        int idx = IDX(g,n.x,n.y);
        if(n.x >= 0 && n.x < g->w && n.y >= 0 && n.y < g->h &&
           AT(g, n.x,n.y) != '#' && !visited[idx]) {
          dist[idx] = 1 + dist[IDX(g, at.x, at.y)];
          visited[idx] = 1;
          enq(q, n);
        }
      }
    }
  }
  free(visited);
  return dist;
}

typedef struct robots_contains {
  robots key;
  bool value;
} robots_contains;

long move_together(grid *g) {
  // A* , win if every robot is on its shelter
  long *dist_grid[MAX_POS];
  for(int i=0;i<g->num_pos;i++) {
    dist_grid[i] = distance_grid(g, i);
  }

  pqueue openSet = pq_init(robots, cmp_robots, eq_robots);
  robots_contains *openSet_items = NULL;

  rpos_score *gScore = NULL;
  hmdefault(gScore, 999999999);

  robots init = {0};
  rpos destination = {0};
  long init_fScore = 0;
  for(int i=0;i<g->num_pos;i++) {
    init.r.p[i] = g->robot[i];
    long d = dist_grid[i][IDX(g,g->robot[i].x, g->robot[i].y)];
    if(d > init_fScore) init_fScore = d;
    destination.p[i] = g->shelter[i];
  }
  init.score = init_fScore;

  hmdefault(openSet_items, false);
  hmput(openSet_items, init, true);
  hmput(gScore, init.r, 0);

  pq_enq(openSet, init);
  long shortest = 99999999;

  while(openSet.size) {
    robots at;
    pq_deq(openSet, at);
    hmput(openSet_items, at, false);

    if(eq_rpos(&at.r, &destination)) {
      if(at.moves < shortest) {
        shortest = at.moves;
        goto done;
      }
    } else {
      for(int i=0;i<4;i++) {
        pos d = dirs[i];
        robots n = at;
        long heuristic = 0;
        for(int j=0;j<g->num_pos;j++) {
          pos np = n.r.p[j];
          np.x += d.x;
          np.y += d.y;
          char c = AT(g, np.x, np.y);
          if(c == '.' || c == 'S') {
            n.r.p[j] = np;
            n.moves = at.moves + 1;
            long d = dist_grid[j][IDX(g,np.x,np.y)];
            if(d > heuristic) heuristic = d;
          }
        }
        if(n.moves > at.moves && n.moves < shortest) {
          long tentative_gScore = hmget(gScore, at.r) + 1;
          n.score = tentative_gScore + heuristic;
          if(tentative_gScore < hmget(gScore, n.r)) {
            hmput(gScore, n.r, tentative_gScore);

            if(!hmget(openSet_items, n)) {
              hmput(openSet_items, n, true);
              pq_enq(openSet, n);
            }
          }
        }
      }
    }
  }
 done:
  hmfree(gScore);
  hmfree(openSet_items);
  pq_free(&openSet);
  return shortest;
}

void day10(Day *day) {
  parse(day->input);

  long total = 1, total2 = 1;
  for(int i=0;i<last_grid;i++) {
    grid *g = &grids[i];
    long sum = 0;
    for(int j=0;j<g->num_pos;j++) {
      // move robotN to shelterN
      pos start = g->robot[j], end = g->shelter[j];
      //printf("g: %d, move robot %d (%d,%d) to (%d,%d)\n", i, j, start.x, start.y, end.x, end.y);
      sum += grid4_shortest_distance(g, g->w, g->h, start.x, start.y, end.x, end.y, can_move);
    }
    total *= sum;
    long p2 = move_together(g);
    printf("g(%d) = %ld\n", i, p2);
      total2 *= p2;
  }
  PART1(total);
  PART2(total2);

}
