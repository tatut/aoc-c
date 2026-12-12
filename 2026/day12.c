#include "../aoc.h"

// 5 for example, 19 for real
#define SZ 19

typedef struct pos {
  int x,y;
} pos;

typedef struct room {
  char name;
  char *recursive;
  char *mundane;
} room;



pos exits[4] = {
  [UP] =    { .x = SZ/2, .y =    0 },
  [RIGHT] = { .x = SZ-1, .y = SZ/2 },
  [DOWN] =  { .x = SZ/2, .y = SZ-1 },
  [LEFT] =  { .x =    0, .y = SZ/2 }
};

typedef struct path {
  dir4 from, to; // exit
} path;

typedef enum PathName { UP_RIGHT, UP_LEFT, UP_DOWN, DOWN_LEFT, DOWN_RIGHT, LEFT_RIGHT } PathName;

path paths[6] = {
  {.from = UP, .to = RIGHT},
  {.from = UP, .to = LEFT},
  {.from = UP, .to = DOWN},
  {.from = DOWN, .to = LEFT},
  {.from = DOWN, .to = RIGHT},
  {.from = LEFT, .to = RIGHT}
};

const char *path_debug[] = { "Up<->Right", "Up<->Left", "Up<->Down", "Down<->Left", "Down<->Right", "Left<->Right"};
const char *exit_debug[] = { "UP", "RIGHT", "DOWN", "LEFT" };

u8 path_id(dir4 from, dir4 to) {
  for(u8 i=0;i<6;i++) {
    if((paths[i].from == from && paths[i].to == to) ||
       (paths[i].to == from && paths[i].from == to))
      return i;
  }
  fprintf(stderr, "No such path %d <-> %d\n", from, to);
  exit(1);
}

#define MAX_ROOMS (122-35+1)
#define R(ch) (ch-35)

typedef struct distances {
  u64 d[MAX_ROOMS][6]; // distances for room between any pair of exits
} distances;

#define AT(g,x,y) (g)[(SZ+1)*(y)+(x)]

void dump(char *g) {
  for(int y=0;y<SZ;y++) {
    for(int x=0;x<SZ;x++) {
      printf("%c", AT(g, x, y));
    }
    printf("\n");
  }
}

bool can_move(void *gptr, int fromx, int fromy, int tox, int toy) {
  //printf("can move %d,%d => %d,%d == %c\n", fromx, fromy, tox, toy, AT((char*)gptr, tox,toy));
  return (AT((char*)gptr, tox,toy) == '.');
}
void parse(room *rooms, str lines) {
  while(lines.len > 1) {
    char r;
    if(str_scan("Room \"%c\":\n\n%*", lines, &r, &lines)) {
      char *recursive = lines.data;
      //printf("\n\n===== ROOM %c =====\n", r);
      //printf("recursive:\n");
      //dump(recursive);
      lines = str_trim(str_drop(lines, (SZ+1)*SZ));
      char *mundane = lines.data;
      lines = str_trim(str_drop(lines, (SZ+1)*SZ));
      //printf("mundane:\n");
      //dump(mundane);
      rooms[R(r)] = (room){.name = r, .recursive=recursive, .mundane=mundane};
    }
  }
}

/* bfs with state: (x,y, side = l,r,u,d)
 * side means what side of the character we are on
 *
 *
 * A B C
 *
 * D|E F
 *
 * G H I
 *
 * this means we are on the "left" exit of the E room
 * we always try to move through a room onto the next one.
 */
typedef struct roomp {
  int x, y; // position  in grid
  dir4 exit;  // what exit we are at
  u64 cost;
} roomp;


inline bool roomp_eq(roomp a, roomp b) {
  return (a.x == b.x && a.y == b.y); // && a.exit == b.exit);
}

#define NO_PATH 999999999999999999


void bfs_distances(room *room, char *g, distances *current, distances *out) {
  // calculate distances for each exit pair
  u8 visited[SZ][SZ][6]; // directions are each bit
  queue q = initq(roomp);
  for(int i=0;i<6;i++) {
    path p = paths[i];
    pos startp = exits[p.from], endp = exits[p.to];

    roomp start = (roomp){.x = startp.x, .y = startp.y, .exit = p.from};
    roomp end =   (roomp){.x = endp.x,   .y = endp.y,   .exit = p.to};

    enq(q, start);

    u8 rid = R(room->name);
    u64 *max = &out->d[rid][i];
    *max = NO_PATH;

    bzero(visited, sizeof(visited));
    visited[start.y][start.x][i] = 1;

    while(q.size) {
      roomp at = deq(q, roomp);
      if(roomp_eq(at, end)) {

        // if the side we are on, is not the same, also
        // add that
        if(at.exit != end.exit) {
          char endr = AT(g, end.x, end.y);
          at.cost += current->d[R(endr)][path_id(at.exit,end.exit)];
        }

        //printf("%d=%s path from (%d,%d) to (%d,%d) => %llu\n", i, path_debug[i], start.x, start.y, end.x, end.y, at.cost);
        if(at.cost < *max) {
          *max = at.cost;
        }
      } else {
        for(int j=0;j<4;j++) {
          if(j == at.exit) continue;
          roomp n = at;

          char r = AT(g,n.x,n.y); // room we are going through
          // cost = current exit + dir
          // next exit = invert of the exit we went to
          // if we went right, then we are at next rooms left

          u8 pi = path_id(at.exit, j);
          switch(j) {
          case UP:    n.exit = DOWN;  n.y--; break;
          case RIGHT: n.exit = LEFT;  n.x++; break;
          case DOWN:  n.exit = UP;    n.y++; break;
          case LEFT:  n.exit = RIGHT; n.x--; break;
          }

          if(n.x < 0 || n.y < 0 || n.x >= SZ || n.y >= SZ) continue;


          u64 c = current->d[R(r)][pi];
          if(c == NO_PATH) continue;
          if(c == 0) {
            //printf(" cost for room '%c' path %s => %llu\n", r, path_debug[pi], c);
            exit(1);
            }
          n.cost += c;
          if(n.cost < *max || !visited[n.y][n.x][j]) {
            visited[n.y][n.x][j] = 1;
            enq(q, n);
          }
        }
      }
    }
  }
  freeq(&q);
}

void distance_all(distances *d, int r, u64 v) {
  for(int i=0;i<6;i++) {
    d->d[r][i] = v;
  }
}

#define SWAP(a,b) do { tmp = a; a = b; b = tmp; }while(false)

void day12(Day *day) {
  if(SZ == 5 && !day->example) {
    printf("compiled with example!\n");
    exit(1);
  } else if(SZ == 19 && day->example) {
    printf("compiled without example\n");
    exit(1);
  }
  // allocate rooms and 2 distance buffers keyed by char-48
  room *rooms = calloc(MAX_ROOMS, sizeof(room));
  distances *dist0 = calloc(1, sizeof(distances));
  distances *dist1 =  calloc(1, sizeof(distances));
  distances *tmp;

  // initial "rooms" are the mundane blocks with every paths between all exits
  // being either 1 one max long
  distance_all(dist0, R('.'), 1);
  distance_all(dist0, R('#'), NO_PATH);

  parse(rooms, day->input);
  for(int i=0;i<MAX_ROOMS;i++) {
    if(!rooms[i].name) continue;
    //printf("------------\n");
    //dump(rooms[i].mundane);
    bfs_distances(&rooms[i], rooms[i].mundane, dist0, dist1);
    /*for(int j=0;j<6;j++) {
      if(dist1->d[i][j] != NO_PATH)
        printf("room %c path %s: %llu\n", rooms[i].name, path_debug[j], dist1->d[i][j]);
        }*/
  }

  // 8 recursions!
  for(int rec=0;rec<9;rec++) {
    SWAP(dist0, dist1);
    for(int i=0;i<MAX_ROOMS;i++) {
      if(!rooms[i].name) continue;

      //dump(rooms[i].recursive);
      bfs_distances(&rooms[i], rooms[i].recursive, dist0, dist1);
    }
  }


  PART1((long)dist1->d[R('T')][LEFT_RIGHT] - 1);

}
