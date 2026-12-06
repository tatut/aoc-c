#include "../aoc.h"

#define MAX_ID 2027
#define MAX_CONNECTIONS 4

typedef struct light {
  u16 id;
  u16 connections[4];
  u16 num_connections;
  int x, y;                 // 0 means unknown
} light;

light lights[MAX_ID];

#define W 42
#define H 42
#define GRID(x, y)                                                             \
  ((x < 1 || x >= W || y < 1 || y >= H) ? 0 : grid[(y) * W + (x)])
u16 grid[W * H];

#define AT(l, nth) &lights[(l)->connections[(nth)]]


void add_conn(light *l, u16 to) {
  if (l->num_connections == MAX_CONNECTIONS) {
    fprintf(stderr, "Light has max connections\n");
    exit(1);
  }
  l->connections[l->num_connections++] = to;
}


typedef struct dist {
  u16 dist;
  u16 id;
} dist;

typedef struct pos {
  u16 x;
  u16 y;
} pos;


/*
 * take corner (+)
 * the y coordinate is the shortest distance
 * to any (-)
 *
 * the x coordinate is the shortest distance
 * to any (|)
 *
 *    123456789
 *   +------------ <- the y side
 * 1 |       .
 * 2 |.......X
 * 3 |
 * 4 |
 * 5 |
 *   ^
 *   the x side
 *
 *
 */

bool contains(u16 *ids, int num_ids, u16 id) {
  for (int i = 0; i < num_ids; i++) {
    if (ids[i] == id)
      return true;
  }
  return false;
}

// calculate all distances to given side ( position
int distance_to_edge(u16 from, u16 *edge_ids, int num_edge_ids) {
  queue q = initq(dist);
  dist init = (dist){.id = from, .dist = 0};
  enq(q, init);
  int distance = 9999;
  bool *visit = calloc(MAX_ID, 1);
  visit[from] = 1;

  while (q.size) {
    dist at = deq(q, dist);
    if (contains(edge_ids, num_edge_ids, at.id)) {
      //printf("found distance to edge! dist: %d, from: %d\n", at.dist, from);
      if (at.dist < distance) {
        distance = at.dist;
      }
    } else {
      // enq unvisited neighbors
      light *l = &lights[at.id];
      for (int i = 0; i < l->num_connections; i++) {
        u16 n = l->connections[i];
        if (!visit[n]) {
          visit[n] = 1;
          dist v = (dist){.id=n,.dist=at.dist+1};
          enq(q,v);
        }
      }
    }
  }
  freeq(&q);
  free(visit);
  return distance;
}

int *distances_to_edge(u16 edge_start) {
  u16 edge[42] = {edge_start};
  u16 num_edge = 1;
  light *at = &lights[edge_start];
  u16 prev = edge_start;
  while (at->num_connections == 3) {
    for (int i = 0; i < 3; i++) {
      light *c = &lights[at->connections[i]];
      if (c->id != prev && c->num_connections == 3) {
        edge[num_edge++] = c->id;
        prev = at->id;
        at = c;
        goto found;
      }
    }
    break;
  found:;
  }

  int *distances = calloc(MAX_ID, sizeof(int));
  for (int i = 1; i < MAX_ID; i++) {
    if (!lights[i].id)
      continue;
    distances[i] = distance_to_edge(i, edge, num_edge);
  }
  return distances;
}


u16 part1() {
  // bfs, the middle is the last one left in the queue
  queue q = initq(u16);
  bool *visited = calloc(10000, 1);
  for (u16 i = 0; i < MAX_ID; i++) {
    if (lights[i].num_connections == 2) {
      enq(q, i);
    }
  }

  while (q.size > 1) {
    u16 at = deq(q, u16);
    light *l = &lights[at];
    for (int i = 0; i < l->num_connections; i++) {
      u16 to = l->connections[i];
      if (!visited[to]) {
        visited[to] = 1;
        enq(q, to);
      }
    }
  }
  u16 out = deq(q, u16);
  freeq(&q);
  free(visited);
  return out;
}

void day6(Day *day) {
  char result[16];
  int len;
  bzero(lights, sizeof(lights));
  bzero(grid, sizeof(grid));
  str line, lines = day->input;
  while (str_each_line(&lines, &line)) {
    long id = str_to_long_rest(line, &line);
    line = str_drop(line, 1); // drop dash
    str conn;
    light *a = &lights[id];
    a->id = id;
    while (str_splitat_all(line, ",", &conn, &line)) {
      long to = str_to_long(conn);
      light *b = &lights[to];
      b->id = to;
      add_conn(a, to);
      add_conn(b, id);
    }
  }

  PART1((long) part1());

  u16 corners[4];
  int c=0;
  for (int i = 1; i < MAX_ID; i++) {
    if(lights[i].num_connections == 2) corners[c++] = i;
  }

  lights[1].x = 47; lights[1].y = 30;
  lights[2].x = 29; lights[2].y = 59;
  lights[3].x = 56; lights[3].y = 35;


  int p2x,p2y;
  // for each corner, take the two edge sides and measure distances to it
  for (int a = 0; a < 4; a++) {
    int *x_distances = distances_to_edge(lights[corners[a]].connections[0]);
    int *y_distances = distances_to_edge(lights[corners[a]].connections[1]);

    pos *coords = calloc(MAX_ID, sizeof(pos));
    for (int i = 1; i < MAX_ID; i++) {
      coords[i] = (pos){.x = x_distances[i], .y=y_distances[i]};
    }

    pos one = coords[1], two = coords[2];
    pos _2026 = coords[2026];
    // the delta between the actual calculated coords and the
    // reference coords must be the same for our orientation to be valid
    if (one.x - two.x == 47 - 29 && one.y - two.y ==  30 - 59) {
      p2x = _2026.x + 47 - one.x;
      p2y = _2026.y + 30 - one.y;
      goto done;
    } else if (one.y - two.y == 47 - 29 && one.x - two.x == 30 - 59) {
      // swap x/y and check again
      p2x = _2026.y + 47 - one.y;
      p2y = _2026.x + 30 - one.x;
      goto done;
    }

  }
done:
  len = snprintf(result, 16, "%d,%d", p2x, p2y);
  set_str_answer(&day->part2, (str){.len=len,.data=result});

}
