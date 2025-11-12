#ifndef Queue_H_
#define Queue_H_

#include <pthread.h>
#include <sys/time.h>

typedef struct node queue_node;
typedef queue_node* Node;
typedef struct Queue_t our_queue;
typedef our_queue* Queue;



Queue creatQueue();

void destroyQueue(Queue queue);

int getSizeOfQueue(Queue queue);

void QueueremoveByKey(Queue queue, int node_key);

void enQueue(Queue queue, int node_key, struct timeval *t);

int deQueue1(Queue queue);


int deQueue2(Queue queue, struct timeval **t);

int getSizeOfQueue(Queue queue);

int QueueDropRandomSingelton(Queue queue, int index);

int queueRandomDrop(Queue queue);

int deQueueLast(Queue queue);




#endif