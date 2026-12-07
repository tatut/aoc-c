#include "../aoc.h"
#include "z3.h"
#include <stdlib.h>


typedef struct pos {
  long x, y;
}pos;

typedef enum type { AT, BETWEEN, FROM } type;

#define MAX_NAMES 4096
str names[MAX_NAMES];
int last_name;

typedef struct item {
  int name, aname, bname; // name of this node (and possible refs)
  pos at;
  type t;
} item;

item items[1000];
int last_item;

int name_idx(str name) {
  for(int i=0;i<last_name;i++) {
    if(str_eq(names[i], name)) return i;
  }
  int idx = last_name;
  names[last_name++] = name;
  return idx;
}

void parse(str lines) {
  str line;
  bzero(items, sizeof(items));
  bzero(names, sizeof(names));
  last_item = 0;
  last_name = 0;
  while (str_each_line(&lines, &line)) {
    item it = {0};
    str name, aname, bname;
    switch (str_scan_any(line, 3,
                         "%s is %ld,%ld from %s", (void *[]){&name, &it.at.x, &it.at.y, &aname},
                         "%s is between %s and %s", (void *[]){&name, &aname, &bname},
                         "%s is at %ld,%ld", (void *[]){&name, &it.at.x, &it.at.y})) {
    case 0:
      it.t = FROM;
      it.aname = name_idx(aname);
      break;
    case 1:
      it.t = BETWEEN;
      it.aname = name_idx(aname);
      it.bname = name_idx(bname);
      break;
    case 2:
      it.t = AT;
      break;
    default:
      goto badline;
    }
    it.name = name_idx(name);
    items[last_item++] = it;
  }
  return;
badline:
  fprintf(stderr, "Bad line: %.*s\n", (int)line.len, line.data);
  exit(1);
}

void day7(Day *day) {
  parse(day->input);

  char buf[32];
  Z3_ast name_x[last_name];
  Z3_ast name_y[last_name];
  Z3_config cfg = Z3_mk_config();
  Z3_context ctx = Z3_mk_context(cfg);
  Z3_sort real_sort = Z3_mk_real_sort(ctx);
  Z3_solver s = Z3_mk_solver(ctx);

  // declare <name>x and <name>y
  for (int i = 0; i < last_name; i++) {
    snprintf(buf, 16, "%.*sx", (int)names[i].len, names[i].data);
    name_x[i] = Z3_mk_const(ctx, Z3_mk_string_symbol(ctx, buf), real_sort);
    snprintf(buf, 16, "%.*sy", (int)names[i].len, names[i].data);
    name_y[i] = Z3_mk_const(ctx, Z3_mk_string_symbol(ctx, buf), real_sort);
  }

  // write formula for each item
  for (int i = 0; i < last_item; i++) {
    item it = items[i];
    switch(it.t) {
      case AT:
        // assert x and y directly
        Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, name_x[it.name], Z3_mk_real(ctx, it.at.x, 1)));
        Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, name_y[it.name], Z3_mk_real(ctx, it.at.y, 1)));
        break;
    case FROM:
      // assert delta to other one
      Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, name_x[it.name],
                                        Z3_mk_add(ctx, 2,
                                                  (Z3_ast[]){name_x[it.aname],
                                                             Z3_mk_real(ctx, it.at.x, 1)})));
      Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, name_y[it.name],
                                        Z3_mk_add(ctx, 2,
                                                  (Z3_ast[]){name_y[it.aname],
                                                             Z3_mk_real(ctx, it.at.y, 1)})));
      break;
      case BETWEEN:
        Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, name_x[it.name],
                                          Z3_mk_div(ctx,
                                                    Z3_mk_add(ctx, 2,
                                                              (Z3_ast[]){name_x[it.aname],
                                                                         name_x[it.bname]}),
                                                    Z3_mk_real(ctx, 2, 1))));
        Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, name_y[it.name],
                                          Z3_mk_div(ctx,
                                                    Z3_mk_add(ctx, 2,
                                                              (Z3_ast[]){name_y[it.aname],
                                                                         name_y[it.bname]}),
                                                    Z3_mk_real(ctx, 2, 1))));

        break;
    }
  }
  Z3_solver_check(ctx, s);

  pos shovel;
  pos x;

  Z3_model m = Z3_solver_get_model(ctx, s);
  int num_consts = Z3_model_get_num_consts(ctx,m);
  for(int i=0;i<num_consts;i++) {
    Z3_func_decl decl = Z3_model_get_const_decl(ctx, m, i);
    Z3_symbol sym = Z3_get_decl_name(ctx, decl);
    if (Z3_get_symbol_kind(ctx, sym) == Z3_STRING_SYMBOL) {
      Z3_string name = Z3_get_symbol_string(ctx, sym);
      long *to = NULL;
      if(strcmp(name, "Xx")==0) {
        to = &x.x;
      } else if(strcmp(name, "Xy")==0) {
        to = &x.y;
      } else if(strcmp(name, "SHOVELx")==0) {
        to = &shovel.x;
      } else if(strcmp(name, "SHOVELy")==0) {
        to = &shovel.y;
      }
      if(to) {
        Z3_ast v = Z3_model_get_const_interp(ctx, m, decl);
        *to = atoi(Z3_ast_to_string(ctx,v));
      }
    }
  }

  int len = snprintf(buf, 32, "%ld,%ld", shovel.x,shovel.y);
  set_str_answer(&day->part1, (str){.len = len, .data = buf});
  len = snprintf(buf, 32, "%ld,%ld", x.x,x.y);
  set_str_answer(&day->part2, (str){.len = len, .data = buf});

}
