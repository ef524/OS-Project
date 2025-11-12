#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <malloc.h>
#include <assert.h>
#include <sys/time.h>
#include "Queue.h"
#include "segel.h"
#include <math.h>

////////////////////////////////////// Queue Node /////////////////////////////////////////////
struct node
{
    int key;
    struct timeval *arrival_time;
    //struct timeval *dispatch;
    struct node* next_node;
};

Node creatQueueNode(int key)
{
    Node new_node = malloc(sizeof(*new_node));
    if(new_node == NULL){
        return NULL;
    }
    new_node->key= key;
    new_node->next_node=NULL;
    new_node->arrival_time=NULL;
    return new_node;
}

void destroyQueueNode(Node node)
{
    int x=1;
    while(x != 0 && node != NULL){
        free(node);
        x=0;
    }
}


/////////////////////////////////////////////////// Queue ////////////////////////////////////////////
struct Queue_t{
    struct node* first;
    struct node* last;
    unsigned int queue_size;
    pthread_mutex_t queue_mutex;
    pthread_cond_t cond;
    pthread_cond_t cond_deq;
};

Queue creatQueue()
{
    Queue queue = malloc(sizeof(*queue));
    if(queue == NULL){
        return NULL;
    }
    queue->last=NULL;
    queue->queue_size=0;
    queue->first=NULL;


    pthread_mutex_init(&(queue->queue_mutex), NULL);
    pthread_cond_init(&(queue->cond), NULL);
    return queue;
}

void queueClear(Queue queue)
{
    if(queue == NULL){
        return;
    }

    int i=0;
    int nodes_num = queue->queue_size;
    while(i<nodes_num){
        Node node = queue->first;
        queue->first=queue->first->next_node;
        if(node != NULL){
            destroyQueueNode(node);
        }
        i++;
    }

    queue->queue_size=0;
}



void destroyQueue(Queue deleted_queue)
{
    if(deleted_queue != NULL){
        Node iterator = deleted_queue->first;
        if(iterator != NULL){
            Node temp = iterator;
            while(iterator != NULL){
                temp = iterator->next_node;
                free(iterator);
                iterator = temp;
            }
        }
        /////// here the queue is empty , we should delete it
        pthread_mutex_destroy(&deleted_queue->queue_mutex);
        pthread_cond_destroy(&deleted_queue->cond);
        /////check if we should destroy the timer
        free(deleted_queue);
    }
}


/////////////////////////////////////////////// helper functions ////////////////////////////////

bool isEmptyQueue(Queue queue){
    if(queue->queue_size == 0){
        return true;
    }
    return false;
}


int getSizeOfQueue(Queue queue)
{
    int queue_size = 0;
    pthread_mutex_lock(&queue->queue_mutex);
    queue_size = queue->queue_size;
    pthread_mutex_unlock(&queue->queue_mutex);
    return queue_size;
}


int queueRandomDropAux(Queue queue, int index)
{
    int key;
    if(queue->queue_size == 1){
        if(queue->first->arrival_time != NULL){
            free(queue->first->arrival_time);
        }
        key=queue->first->key;
        destroyQueueNode(queue->first);
        queue->first=NULL;
        queue->last=NULL;
        queue->queue_size-=1;
        return key;
    }
    if(index==0){
        Node temp = queue->first;
        queue->first=queue->first->next_node;
        if (temp->arrival_time != NULL)
        {
            free(temp->arrival_time);
        }
        key=temp->key;
        destroyQueueNode(temp);
        queue->queue_size-=1;
        return key;
    }

    int counter=0;
    Node ptr=queue->first;
    int y = index-1;
    while(counter != y){
        ptr = ptr->next_node;
        counter+=1;
    }
    int x = index+1;
    if(x == queue->queue_size){
        queue->last=ptr;
    }
    Node temp = ptr->next_node;
    ptr->next_node=temp->next_node;
    if(temp->arrival_time != NULL){
        free(temp->arrival_time);
    }
    key=temp->key;
    destroyQueueNode(temp);
    queue->queue_size-=1;
    return key;
}


/// remove a node by its key
void QueueremoveByKey(Queue queue, int node_key)
{
    pthread_mutex_lock(&queue->queue_mutex);
    Node prev_node;
    Node wanted_node;
    Node temp=queue->first;
    if(temp->key == node_key){
        queue->first=queue->first->next_node;
        destroyQueueNode(temp);
    }
    else{

        while(temp->next_node != NULL)
        {
            if(temp->next_node->key == node_key){
                prev_node=temp;
                wanted_node=temp->next_node;
                break;
            }
            temp=temp->next_node;
        }
        if(wanted_node->next_node == NULL){
            queue->last=prev_node;
        }
        prev_node->next_node=wanted_node->next_node;
        destroyQueueNode(wanted_node);
    }
    queue->queue_size-=1;
    pthread_mutex_unlock(&queue->queue_mutex);
}





//////////////////////////////////////////////// Queue Functions ////////////////////////////////////////

/// add new node node with specific key to las of the queue
void enQueue(Queue queue, int node_key, struct timeval *t) {
    pthread_mutex_lock(&queue->queue_mutex);
    Node new_node = creatQueueNode(node_key);
    if (new_node != NULL) {

    new_node->arrival_time = t;
    if (isEmptyQueue(queue)) {
        queue->last = new_node;
        queue->first = new_node;

    } else {
        queue->last->next_node = new_node;
        queue->last = new_node;
    }
    queue->queue_size+=1;
    pthread_cond_signal(&queue->cond);
    }
    pthread_mutex_unlock(&queue->queue_mutex);
}

/// removes the first of the queue
int deQueue1(Queue queue)
{
    int key=-1;
    pthread_mutex_lock(&queue->queue_mutex);
    if(!isEmptyQueue(queue)) {
        Node node = queue->first;
        key = node->key;

        if (node->arrival_time != NULL) {
            free(node->arrival_time);
        }

        queue->first = queue->first->next_node;
        destroyQueueNode(node);
        queue->queue_size-=1;
        pthread_cond_signal(&queue->cond_deq);

    }
    pthread_mutex_unlock(&queue->queue_mutex);
    return key;
}

/// delete the last node and free its arrival_time time , return its key
int deQueue2(Queue queue, struct timeval **t)
{
    int key;
    pthread_mutex_lock(&queue->queue_mutex);
    while(isEmptyQueue(queue)){
        pthread_cond_wait(&queue->cond, &queue->queue_mutex);
    }
    Node node=queue->first;
    key = node->key;
    if(t == NULL){
        if(node->arrival_time != NULL){
            free(node->arrival_time);
        }
    }
    else
    {
        *t = node->arrival_time;

    }
    
    queue->first=queue->first->next_node;
    destroyQueueNode(node);
    queue->queue_size-=1;
    pthread_cond_signal(&queue->cond_deq);
    pthread_mutex_unlock(&queue->queue_mutex);
    return key;
}



int queueRandomDrop(Queue queue)
{
    pthread_mutex_lock(&queue->queue_mutex);

    int percent = (queue->queue_size)*3;
    percent = ceil(percent / 10);

    for (int i = 0; i < percent; i++)
    {
        int fd = queueRandomDropAux(queue, rand() % queue->queue_size);
        Close(fd);
    }
    pthread_mutex_unlock(&queue->queue_mutex);
    return percent;
}

int deQueueLast(Queue queue)
{
    pthread_mutex_lock(&queue->queue_mutex);

    if (isEmptyQueue(queue)) {
        pthread_mutex_unlock(&queue->queue_mutex);
        return -1;
    }

    Node prev = NULL;
    Node curr = queue->first;

    while (curr->next_node != NULL) {
        prev = curr;
        curr = curr->next_node;
    }

    int key = curr->key;
    if (prev != NULL) {
        prev->next_node = NULL;
    } else {
        queue->first = NULL;
    }
    queue->last = prev;
    queue->queue_size -= 1;

    if (curr->arrival_time != NULL) {
        free(curr->arrival_time);
    }
    free(curr);

    pthread_cond_signal(&queue->cond_deq);
    pthread_mutex_unlock(&queue->queue_mutex);

    return key;
}