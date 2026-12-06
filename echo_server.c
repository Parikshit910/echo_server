#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>
#include <stddef.h>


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
    ptr += nwritten;/* code */
  }
  return (n);
}

int main(int argc, char const *argv[])
{
  int i, maxi, maxfd, nready, sockfd, n, iter =  0, confd;
  long open_max = sysconf(_SC_OPEN_MAX);
  struct pollfd client[open_max];
  socklen_t clilen;
  char buff[1024];
  struct sockaddr_in servaddr, cliaddr;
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
  
  for (int i = 0; i < 1024; i++)
  {
    client[i].fd = -1;
  }
  client[0].fd = listenfd;  
  client[0].events = POLLRDNORM;
  maxi = 0;

for (  ;  ;   )
{
  nready = poll(client, maxi + 1, -1);
  if (nready < 0)
  {
    if (errno == EINTR)
    {
      continue;
    }
    perror("poll");
    exit(EXIT_FAILURE);
  }
  
  if (client[0].revents & POLLRDNORM)
  {
    clilen = sizeof(cliaddr);
    confd = accept(listenfd, (struct sockaddr *)&cliaddr, &clilen);
    if (confd < 0)
    {
      if(errno == EINTR){
        continue;
      }
      perror("accept");
      continue;
    }
    
    for ( i = 0; i < open_max; i++)
    {
      if (client[i].fd < 0)
      {
        client[i].fd = confd;
        client[i].events = POLLRDNORM;
        break;
      }
      
    }
    if (i == open_max)
    {
      close(confd);
      fprintf(stderr, "Too many connection");
      continue;
    }
    if (i > maxi)
    {
      maxi  = i;
    }
    if (--nready <= 0)
    {
      continue;
    }
    
  }
  for (int k = 1; k <= maxi ; k++)
  {
    if ((sockfd = client[k].fd) < 0)
    {
      continue;
    }
    if (client[k].revents & (POLLRDNORM | POLLERR | POLLHUP))
    {
      if ((n = read(sockfd, buff, sizeof(buff)))  < 0)
      {
        if (errno == ECONNRESET)
        {
          close(sockfd);
          client[k].fd = -1;    
        }else
        {
          perror("read error");
        }        
      }else if (n == 0)
      {
        close(sockfd);
        client[k].fd = -1;
      }else
      {
        if (writen(sockfd, buff, n) != n) 
        {
            perror("data not echoed completely");
            exit(EXIT_FAILURE);
        }
      }
      if (--nready <= 0)
      {
        break;
      }            
    }
    
  }
  
}

  
  return 0;
}



