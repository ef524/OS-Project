#ifndef __REQUEST_H__
#define __REQUEST_H__
#include "threadInfo.h"
#include "Queue.h"
int requestHandle(Queue queue,int fd, struct threadInfo* thread_info, struct timeval* arrival_time, struct timeval* dispatch_time, int index);

#endif
