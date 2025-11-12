#include "segel.h"
#include "request.h"
#include "Queue.h"
#include <stdlib.h>
#include "threadInfo.h"

// 
// server.c: A very, very simple web server
//
// To run:
//  ./server <portnum (above 2000)>
//
// Repeatedly handles HTTP requests sent to this port number.
// Most of the work is done within routines written in request.c
//

// HW3: Parse the new arguments too

int size_g5 = 0;
pthread_cond_t cond_g5;
pthread_mutex_t mutex_g5;
int num_of_threads_g5;


void getargs(int *port, int* size_of_queue, char** algorithim_for_scheduling,int* max_size, int argc, char *argv[])
{
    if (argc < 5) {
	    fprintf(stderr, "Usage: %s <port>\n", argv[0]);
	    exit(1);
    }
    *port = atoi(argv[1]);
    *algorithim_for_scheduling = argv[4];
    *size_of_queue = atoi(argv[3]);
    //*max_size = atoi(argv[5]);
     if (strcmp(*algorithim_for_scheduling, "dynamic") == 0) {
	 if (argc > 5) {
     *max_size = atoi(argv[5]);
	 } else {
				fprintf(stderr, "Usage: %s <port>\n", argv[0]);
				exit(1);
			}
	 } else {
        // Set a default value for max_size
        *max_size = -1; // Use any default value you prefer
    }
     num_of_threads_g5 = atoi(argv[2]);
}

//void* threadsHelperFunc(void*);


void calculateTimeDiffrence(struct timeval *first_time, struct timeval *second_time){
    second_time->tv_sec -= first_time->tv_sec;

    if (second_time->tv_usec >= first_time->tv_usec)
    {
        second_time->tv_usec-=first_time->tv_usec;
    }
    else
    {
        second_time->tv_sec-=1;
        second_time->tv_usec = second_time->tv_usec - first_time->tv_usec + 1000000;
    }
    return;
}

void* threadsHelperFunc(void* parameters)
{
    void** p = (void**)parameters;
    Queue queue1 = (Queue)p[0];
    Queue queue2 = (Queue)p[1];
    struct threadInfo* threads_info = (struct threadInfo*)p[2];


    while (1)
    {

        struct timeval *dispatch_time = malloc(sizeof(*dispatch_time));
        struct timeval* arrival_time=NULL;
        int key = deQueue2(queue1, &arrival_time);
        gettimeofday(dispatch_time, NULL);
        enQueue(queue2, key, NULL);
        int i=0;
        while(i<num_of_threads_g5){
            if(threads_info[i].thread_id == pthread_self()){
                break;
            }
            i++;
        }
        calculateTimeDiffrence(arrival_time, dispatch_time);
        requestHandle(queue2,key, &threads_info[i], arrival_time, dispatch_time, i);
        QueueremoveByKey(queue2,key);
        Close(key);
        free(arrival_time);
        free(dispatch_time);

        pthread_mutex_lock(&mutex_g5);
        size_g5--;
        pthread_cond_signal(&cond_g5);
        pthread_mutex_unlock(&mutex_g5);
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    struct sockaddr_in cAddress;
    char* algorithim_for_scheduling;
    int listenfd;
    int connfd;
    int port;
    int clientlen;
    int size_of_queue;
	int max_size;

    pthread_mutex_init(&mutex_g5, NULL);
    pthread_cond_init(&cond_g5, NULL);

    getargs(&port, &size_of_queue, &algorithim_for_scheduling,&max_size ,argc, argv);

    // 
    // HW3: Create some threads...
    // 
    pthread_t* threads = (pthread_t *) malloc(num_of_threads_g5*sizeof(pthread_t));
    struct threadInfo* threads_info = malloc(num_of_threads_g5*sizeof(*threads_info));

    void** parameters[3];
    parameters[2]=(void*)threads_info;
    int retVal=0;
    parameters[0]=(void*)creatQueue();


    parameters[1]=(void*)creatQueue();

    int i=0;
    while (i < num_of_threads_g5){
        retVal=pthread_create(&threads[i],NULL,threadsHelperFunc,(void*)parameters);
        if(retVal!=0){
            printf("pthread_create failed in %d_th pass\n",i);
            exit(EXIT_FAILURE);
        }

        threads_info[i].thread_id=threads[i];
        threads_info[i].thread_dynamic=0;
        threads_info[i].thread_static=0;
        threads_info[i].thread_count=0;

        i++;
    }

    
    listenfd = Open_listenfd(port);
    while (1) {
	    clientlen = sizeof(cAddress);
        struct timeval *t = malloc(sizeof(*t));
	    connfd = Accept(listenfd, (SA *)&cAddress, (socklen_t *) &clientlen);

        if(t == NULL){
            printf("WTF malloc failed!");
            exit(1);
        }
        gettimeofday(t, NULL);
        
	    // 
	    // HW3: In general, don't handle the request in the main thread.
	    // Save the relevant info in a buffer and have one of the worker threads 
	    // do the work. 
	    //
        int tmp_size;

        pthread_mutex_lock(&mutex_g5);
        tmp_size=size_g5;
        if(tmp_size >= size_of_queue){
            if(strcmp(algorithim_for_scheduling, "block") == 0){
                while(size_g5 >= size_of_queue){
                    pthread_cond_wait(&cond_g5,&mutex_g5);
                }
                //pthread_mutex_unlock(&mutex_g5);
            }
            else if(strcmp(algorithim_for_scheduling, "dt") == 0){
                Close(connfd);
                pthread_mutex_unlock(&mutex_g5);
                free(t);
                continue;
            }
            else if(strcmp(algorithim_for_scheduling, "dh") == 0){
                int new_fileDiscriptor_for_connection = deQueue1((Queue)parameters[0]);

                if (new_fileDiscriptor_for_connection == -1)
                {
                    Close(connfd);
                    pthread_mutex_unlock(&mutex_g5);
                    free(t);
                    continue;
                }

                size_g5-=1;
                Close(new_fileDiscriptor_for_connection);
            }
            else  if (strcmp(algorithim_for_scheduling, "bf") == 0) {
				while (size_g5 > 0 || num_of_threads_g5 > 0) {
				pthread_cond_wait(&cond_g5, &mutex_g5);
					}
					    continue;
			} 
			else if (strcmp(algorithim_for_scheduling, "dynamic") == 0) {
					if (max_size != -1 && size_of_queue < max_size) {
						size_of_queue += 1;
					} else {
            Close(connfd);
            pthread_mutex_unlock(&mutex_g5);
            free(t);
            continue;
        }
    } else if(strcmp(algorithim_for_scheduling, "random") == 0){
                int retVal = queueRandomDrop((Queue)parameters[0]);
                size_g5 -= retVal;
            }
			
            else {
                fprintf(stderr, "Usage: %s wtf is this schedalg\n", argv[0]);
	            exit(1);
            }
        }
        pthread_mutex_unlock(&mutex_g5);

	    enQueue((Queue)parameters[0], connfd, t); 
        pthread_mutex_lock(&mutex_g5);
        size_g5 += 1;
        pthread_mutex_unlock(&mutex_g5);
    }

    pthread_cond_destroy(&cond_g5);
    pthread_mutex_destroy(&mutex_g5);
    free(threads);
    free(threads_info);
    return 0;
}


