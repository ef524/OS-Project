//
// request.c: Does the bulk of the work for the web server.
// 

#include "segel.h"
#include "request.h"

void new_prints1(char* buf , char* body,int fd, char *cause, char *errnum, char *shortmsg, char *longmsg, struct threadInfo* thread_informations, struct timeval* arrival_time, struct timeval* dispatch_time, int index_of_thread){
    sprintf(buf, "HTTP/1.0 %s %s\r\n", errnum, shortmsg);
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Content-Type: text/html\r\n");
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Content-Length: %lu\r\n", strlen(body));
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Stat-Req-Arrival:: %lu.%06lu\r\n", arrival_time->tv_sec, (arrival_time->tv_usec));
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Stat-Req-Dispatch:: %lu.%06lu\r\n", dispatch_time->tv_sec, (dispatch_time->tv_usec));
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Stat-Thread-Id:: %d\r\n", index_of_thread);
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Stat-Thread-Count:: %d\r\n", thread_informations->thread_count);
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Stat-Thread-Static:: %d\r\n", thread_informations->thread_static);
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);

    sprintf(buf, "Stat-Thread-Dynamic:: %d\r\n\r\n", thread_informations->thread_dynamic);
    Rio_writen(fd, buf, strlen(buf));
    printf("%s", buf);
}

// requestError(      fd,    filename,        "404",    "Not found", "OS-HW3 Server could not find this file");
void requestError(int fd, char *cause, char *errnum, char *shortmsg, char *longmsg, struct threadInfo* thread_informations, struct timeval* arrival_time, struct timeval* dispatch_time, int index_of_thread) 
{
   char buf[MAXLINE], body[MAXBUF];

   // Create the body of the error message
   sprintf(body, "<html><title>OS-HW3 Error</title>");
   sprintf(body, "%s<body bgcolor=""fffff"">\r\n", body);
   sprintf(body, "%s%s: %s\r\n", body, errnum, shortmsg);
   sprintf(body, "%s<p>%s: %s\r\n", body, longmsg, cause);
   sprintf(body, "%s<hr>OS-HW3 Web Server\r\n", body);

   // Write out the header information for this response
    new_prints1(buf , body , fd , cause , errnum , shortmsg , longmsg , thread_informations , arrival_time , dispatch_time , index_of_thread);
   
   // Write out the content
   Rio_writen(fd, body, strlen(body));
   printf("%s", body);

}


//
// Reads and discards everything up to an empty text line
//
void requestReadhdrs(rio_t *rp)
{
   char buf[MAXLINE];

   Rio_readlineb(rp, buf, MAXLINE);
   while (strcmp(buf, "\r\n")) {
      Rio_readlineb(rp, buf, MAXLINE);
   }
   return;
}

//
// Return 1 if static, 0 if dynamic content
// Calculates filename (and cgiargs, for dynamic) from uri
//
int requestParseURI(char *uri, char *filename, char *cgiargs) 
{
   char *ptr;

   if (strstr(uri, "..")) {
      sprintf(filename, "./public/home.html");
      return 1;
   }

   if (!strstr(uri, "cgi")) {
      // static
      strcpy(cgiargs, "");
      sprintf(filename, "./public/%s", uri);
      if (uri[strlen(uri)-1] == '/') {
         strcat(filename, "home.html");
      }
      return 1;
   } else {
      // dynamic
      ptr = index(uri, '?');
      if (ptr) {
         strcpy(cgiargs, ptr+1);
         *ptr = '\0';
      } else {
         strcpy(cgiargs, "");
      }
      sprintf(filename, "./public/%s", uri);
      return 0;
   }
}

//
// Fills in the filetype given the filename
//
void requestGetFiletype(char *filename, char *filetype)
{
   if (strstr(filename, ".html")) 
      strcpy(filetype, "text/html");
   else if (strstr(filename, ".gif")) 
      strcpy(filetype, "image/gif");
   else if (strstr(filename, ".jpg")) 
      strcpy(filetype, "image/jpeg");
   else 
      strcpy(filetype, "text/plain");
}

void new_prints_dynamic(char* buf ,struct threadInfo* thread_informations , int index_of_thread){
    sprintf(buf, "%sStat-Thread-Id:: %d\r\n", buf, index_of_thread);
    sprintf(buf, "%sStat-Thread-Count:: %d\r\n", buf, thread_informations->thread_count);
    sprintf(buf, "%sStat-Thread-Static:: %d\r\n", buf, thread_informations->thread_static);
    sprintf(buf, "%sStat-Thread-Dynamic:: %d\r\n", buf, thread_informations->thread_dynamic);
}
void requestServeDynamic(int fd, char *filename, char *cgiargs, struct threadInfo* thread_informations, struct timeval* arrival_time, struct timeval* dispatch_time, int index_of_thread)
{
   char buf[MAXLINE], *emptylist[] = {NULL};

   // The server does only a little bit of the header.  
   // The CGI script has to finish writing out the header.
   sprintf(buf, "HTTP/1.0 200 OK\r\n");
   sprintf(buf, "%sServer: OS-HW3 Web Server\r\n", buf);
   //sprinfs..
   sprintf(buf, "%sStat-Req-Arrival:: %lu.%06lu\r\n", buf, arrival_time->tv_sec, (arrival_time->tv_usec));
   sprintf(buf, "%sStat-Req-Dispatch:: %lu.%06lu\r\n", buf, dispatch_time->tv_sec, (dispatch_time->tv_usec));
    new_prints_dynamic(buf , thread_informations , index_of_thread);

   Rio_writen(fd, buf, strlen(buf));

   pid_t pid=Fork();
   if (pid == 0) {
      /* Child process */
      Setenv("QUERY_STRING", cgiargs, 1);
      /* When the CGI process writes to stdout, it will instead go to the socket */
      Dup2(fd, STDOUT_FILENO);
      Execve(filename, emptylist, environ);
   }
   waitpid(pid,NULL,0);
}

void new_prints_static(char* buf ,struct threadInfo* thread_informations , int index_of_thread){
    sprintf(buf, "%sStat-Thread-Id:: %d\r\n", buf, index_of_thread);
    sprintf(buf, "%sStat-Thread-Count:: %d\r\n",buf, thread_informations->thread_count);
    sprintf(buf, "%sStat-Thread-Static:: %d\r\n",buf, thread_informations->thread_static);
    sprintf(buf, "%sStat-Thread-Dynamic:: %d\r\n\r\n",buf, thread_informations->thread_dynamic);
}

void requestServeStatic(int fd, char *filename, int filesize, struct threadInfo* thread_informations, struct timeval* arrival_time, struct timeval* dispatch_time, int index_of_thread) 
{
   int srcfd;
   char *srcp, filetype[MAXLINE], buf[MAXBUF];

   requestGetFiletype(filename, filetype);

   srcfd = Open(filename, O_RDONLY, 0);

   // Rather than call read() to read the file into memory, 
   // which would require that we allocate a buffer, we memory-map the file
   srcp = Mmap(0, filesize, PROT_READ, MAP_PRIVATE, srcfd, 0);
   Close(srcfd);

   // put together response
   sprintf(buf, "HTTP/1.0 200 OK\r\n");
   sprintf(buf, "%sServer: OS-HW3 Web Server\r\n", buf);
   sprintf(buf, "%sContent-Length: %d\r\n", buf, filesize);
   sprintf(buf, "%sContent-Type: %s\r\n", buf, filetype);
   sprintf(buf, "%sStat-Req-Arrival:: %lu.%06lu\r\n", buf, arrival_time->tv_sec, (arrival_time->tv_usec));
   sprintf(buf, "%sStat-Req-Dispatch:: %lu.%06lu\r\n", buf, dispatch_time->tv_sec, (dispatch_time->tv_usec));
    new_prints_static(buf , thread_informations , index_of_thread);


   Rio_writen(fd, buf, strlen(buf));

   //  Writes out to the client socket the memory-mapped file 
   Rio_writen(fd, srcp, filesize);
   Munmap(srcp, filesize);

}

long int getDispatchTimeSec(struct timeval *t1, struct timeval *t2){
   unsigned long int first = t1->tv_sec;
   unsigned long int second = t2->tv_sec;
   return second - first;
}

long int getDispatchTimeMilli(struct timeval *t1, struct timeval *t2){
   unsigned long int first = t1->tv_usec;
   unsigned long int second = t2->tv_usec;
   unsigned long int res = second - first;
   res/=1000;
   return res;
}


// handle a request
int requestHandle(Queue queue,int fd, struct threadInfo* thread_informations, struct timeval* arrival_time, struct timeval* dispatch_time, int index_of_thread)
{
   //counter++
   thread_informations->thread_count++;
   int is_static;
   struct stat sbuf;
   char buf[MAXLINE], method[MAXLINE], uri[MAXLINE], version[MAXLINE];
   char filename[MAXLINE], cgiargs[MAXLINE];
   rio_t rio;

   Rio_readinitb(&rio, fd);
   Rio_readlineb(&rio, buf, MAXLINE);
   sscanf(buf, "%s %s %s", method, uri, version);

   printf("%s %s %s\n", method, uri, version);
   if (strcasecmp(method, "GET")) {
      requestError(fd, method, "501", "Not Implemented", "OS-HW3 Server does not implement this method", thread_informations, arrival_time, dispatch_time,index_of_thread);
      return -1;
   }
   requestReadhdrs(&rio);

   is_static = requestParseURI(uri, filename, cgiargs);
   if (stat(filename, &sbuf) < 0) {
      requestError(fd, filename, "404", "Not found", "OS-HW3 Server could not find this file", thread_informations, arrival_time, dispatch_time,index_of_thread);
      return -1;
   }
    int len = strlen(filename);
    if (len > 5 && strcmp(&filename[len - 5], ".skip") == 0) {
        filename[len - 5] = '\0';
        int last_fd = deQueueLast(queue);
        struct timeval* last_arrival_time = NULL; 
        if (is_static) {
            if (!(S_ISREG(sbuf.st_mode)) || !(S_IRUSR & sbuf.st_mode)) {
                requestError(fd, filename, "403", "Forbidden", "OS-HW3 Server could not read this file", thread_informations, arrival_time, dispatch_time, index_of_thread);
                return -1;
            }
            thread_informations->thread_static++;
            requestServeStatic(fd, filename, sbuf.st_size, thread_informations, arrival_time, dispatch_time, index_of_thread);
        } else {
            if (!(S_ISREG(sbuf.st_mode)) || !(S_IXUSR & sbuf.st_mode)) {
                requestError(fd, filename, "403", "Forbidden", "OS-HW3 Server could not run this CGI program", thread_informations, arrival_time, dispatch_time, index_of_thread);
                return -1;
            }
            thread_informations->thread_dynamic++;
            requestServeDynamic(fd, filename, cgiargs, thread_informations, arrival_time, dispatch_time, index_of_thread);
        }
        if (last_fd != -1) {
            requestHandle(queue,last_fd, thread_informations, last_arrival_time, dispatch_time, index_of_thread); // Adjust this call if needed
            Close(last_fd);
        }
    } else {
   if (is_static) {
      //is_static++
      if (!(S_ISREG(sbuf.st_mode)) || !(S_IRUSR & sbuf.st_mode)) {
         requestError(fd, filename, "403", "Forbidden", "OS-HW3 Server could not read this file", thread_informations, arrival_time, dispatch_time,index_of_thread);
         return 1;
      }
      thread_informations->thread_static++;
      requestServeStatic(fd, filename, sbuf.st_size, thread_informations, arrival_time, dispatch_time, index_of_thread);
      return 1;
   } else {
      //is_dynamic++
      if (!(S_ISREG(sbuf.st_mode)) || !(S_IXUSR & sbuf.st_mode)) {
         requestError(fd, filename, "403", "Forbidden", "OS-HW3 Server could not run this CGI program", thread_informations, arrival_time, dispatch_time,index_of_thread);
         return 0;
      }
      thread_informations->thread_dynamic++;
      requestServeDynamic(fd, filename, cgiargs, thread_informations, arrival_time, dispatch_time, index_of_thread);
      return 0;
   }
}
      return 0;

}


