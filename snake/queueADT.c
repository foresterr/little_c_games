#include <stdlib.h>
#include "queueADT.h"

struct qnode {
  void *data;
  struct qnode *next;
};

struct queue {
  struct qnode *head;
  struct qnode *tail;
  int len;
  void (*data_cleanup_func)(void *data);
};

Queue queue_create(void (*data_cleanup_func)(void *data))
{
  Queue q =  malloc(sizeof(struct queue));
  if (q == NULL) {
    return NULL;
  }
  *q = (struct queue) {
    .head = NULL,
    .tail = NULL,
    .len = 0,
    .data_cleanup_func = data_cleanup_func
  };
  return q;
}

int queue_len(Queue q)
{
  return q->len;
}

void *queue_push(Queue q, void *item)
{
  struct qnode *new = malloc(sizeof(struct qnode));
  if (new == NULL) {
    return NULL;
  }
  new->data = item;
  new->next = NULL;
  if (queue_len(q) == 0) {
    q->head = q->tail = new;
  }
  else {
    q->tail = q->tail->next = new;
  }
  ++q->len;
  return item;
}

void *queue_pop(Queue q)
{
  if (queue_len(q) == 0) {
    return NULL;
  }
  struct qnode *prevhead = q->head;
  void *data = prevhead->data;
  q->head = q->head->next;
  free(prevhead);
  --q->len;
  if (q->len == 0) {
    q->tail = NULL;
  }
  return data;
}

void queue_flush(Queue q)
{
  while (q->len > 0) {
    (q->data_cleanup_func)(queue_pop(q));
  }
}

void queue_destroy(Queue q)
{
  queue_flush(q);
  free(q);
}

void *queue_scan(Queue q, void **scanned)
{
  static struct qnode *current;
  void *data;

  if (q != NULL) {
    current = q->head;
  }
  if (current == NULL) {
    return NULL;
  }
  data = current->data;
  if (scanned != NULL) {
    *scanned = current;
  }
  current = current->next;
  return data;
}

void *queue_remove(Queue q, void **to_remove)
{
  struct qnode **cur, *prev;
  void *data = NULL;
  if (to_remove == NULL || *to_remove == NULL) {
    return NULL;
  }
  for (cur = &q->head, prev = NULL; *cur != NULL; prev = *cur, cur = &(*cur)->next) {
    if (*cur == *to_remove) {
      data = (*cur)->data;
      if (*cur == q->tail) {
        q->tail = prev;
      }
      struct qnode *removed = *cur;
      *cur = (*cur)->next;
      free(removed);
      --q->len;
      break;
    }
  }
  return data;
}

void *queue_peektail(Queue q)
{
  if (q->tail == NULL) {
    return NULL;
  }
  return q->tail->data;
}

void *queue_peekhead(Queue q)
{
  if (q->head == NULL) {
    return NULL;
  }
  return q->head->data;
}
