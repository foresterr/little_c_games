#pragma once

typedef struct queue *Queue;

Queue queue_create(void (*data_cleanup_func)(void *data));
/* queue_create creates a new queue
 * Returns a new queue (pointer to Queue structure)
 * Returns NULL if memory couldn't be allocated
 * Argument (*data_cleanup_func) is pointer to a function to be used when freeing memory taken
 * up by queue node's data. Can be just "free" for data which does not contain any nested
 * dynamically: allocated objects.
 * */

void queue_destroy(Queue q);
/* queue_destroy first flushes the queue, and then frees up memory taken by it
 * */

void queue_flush(Queue q);
/* queue_flush removes all items from the queue; all data is discarded. Queue remains available
 * for reuse.
 * */

void *queue_push(Queue q, void *item);
/* queue_push adds new item to the queue (new items are added at the tail end)
 * Returns data of the new item (mostly to be consistent with other queue manipulation functions)
 * Returns NULL if it wasn't able to create new queue node
 * */

void *queue_pop(Queue q);
/* queue_pop removes item from the queue (items are removed from the head end)
 * Returns removed node data, or NULL if queue is empty
 * */

void *queue_remove(Queue q, void **to_remove);
/* queue_remove removes node pointed to by pointer stored under to_remove (e.g. by queue_scan)
 * and returns pointer to removed node data.
 * If node is not found in the queue, or to_remove is NULL, or pointer stored under to_remove
 * is NULL, returns NULL
 * */

void *queue_scan(Queue q, void **last_scanned);
/* queue_scan returns pointer to data from queue node, writes pointer to node from which data was
 * returned in **scanned (unless **scanned is null, in which case it's ignored), and internally
 * remembers which node to scan next. Scan is initialized if q parameter is a queue, and continued
 * if q is NULL.
 * Usage pattern - call once with q == some queue, then call iteratively with q == NULL.
 * Works well in a for loop.
 * */

void *queue_peektail(Queue q);
/* queue_peektail returns data at q's tail
 * If tail is NULL (queue is empty) returns NULL
 * */

void *queue_peekhead(Queue q);
/* queue_peekhead returns data at q's head
 * If head is NULL (queue is empty) returns NULL
 * */

int queue_len(Queue q);
/* queue_len returns current number of items in the queue
 * */
