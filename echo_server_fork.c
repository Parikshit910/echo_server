#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
ssize_t writen(int fd, const void *vptr, size_t n){
  size_t nleft;
  ssize_t nwritten;
  const char *ptr;

  ptr = vptr;
  nleft = n;
  while (nleft>0)
  {
    if ((nwritten = write(fd,ptr,nleft)) <= 0)
    {
      if (nwritten < 0 && errno == EINTR)
      {
        nwritten = 0;
      }else  return(-1);      
    }
    nleft -= nwritten;
    ptr += nwritten;
  }
  return (n);
}
void sigchld_handler(int signo){
  int i;
  while ((i = waitpid(-1,NULL, WNOHANG)) > 0){
    printf("child terminated %d\n", i);
  };
}
void doit(int sockfd, void *buf, size_t buf_size) {
    ssize_t n;

    for (;;) {
        n = read(sockfd, buf, buf_size);
        
        if (n < 0) {
            if (errno == EINTR) {
                n = 0;
                continue; 
            }
            perror("read");
            break;
        } 
        else if (n == 0) {
            break;
        } 
        else {
            if (writen(sockfd, buf, n) != n) {
                perror("data not echoed completely");
                exit(EXIT_FAILURE);
            }
        }
    }
}

int main(int argc, char const *argv[])
{
  pid_t pid;
  struct sockaddr_in servaddr;
  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port  = htons(7000);
  servaddr.sin_addr.s_addr =  htonl(INADDR_ANY);
  int listenfd = socket(AF_INET, SOCK_STREAM, 0);
  if (listenfd == -1)
  {
    perror("socket");
    exit(EXIT_FAILURE);
  }
  if (bind(listenfd,(struct sockaddr *)&servaddr, sizeof(servaddr)) == -1)  
  {
    perror("bind");
    close(listenfd);
    exit(EXIT_FAILURE);
  }
  if (listen(listenfd,10)==-1)
  {
    perror("listen");
    close(listenfd);
    exit(EXIT_FAILURE);
  }
  printf("server is listening\n");
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = sigchld_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;
  if (sigaction(SIGCHLD, &sa, NULL) < 0)
  {
    perror("sigaction");
    exit(EXIT_FAILURE);
  }
  for (;;)
  {
    struct sockaddr_in cliaddr;
    socklen_t clilen = sizeof(cliaddr);
    int connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &clilen);
    if (connfd < 0)
    {
      perror("accept");
      continue;
    }else
    {
      printf("accept() succeeded\n");
    }
    
    pid = fork();
    if (pid < 0)
    {
      perror("'fork failde");
      close(connfd);
      continue;
    }    
    if ((pid) == 0)
    {
      printf("procces id  is:- %d\n", getpid());
      close(listenfd);
      char buffer[1024];
      ssize_t n;
      doit(connfd,buffer, sizeof(buffer));
      close(connfd);
      _exit(0);
    }

    close(connfd);
  }
  
  
  return 0;
}
