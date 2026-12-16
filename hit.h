#include <stdio.h>
#include <ctype.h>

#define FAST
#ifdef FAST
typedef unsigned short Question;
#define COL(q,i) ((q>>(12-4*i))&15)
#else
typedef struct {
  char col[4];
} Question;
#define COL(q,i) (q.col[i])
#endif

typedef struct qhash {
  Question *q;
  struct qhash *next;
} QuestionHash;
