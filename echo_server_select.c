#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/resource.h>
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
  int i, maxi, maxfd, nready, sockfd, n, iter =  0;
  fd_set allset, rset;
  socklen_t clilen;
  struct rlimit limit;
  if (getrlimit(RLIMIT_NOFILE, &limit) == -1)
  {
    perror("getrlimit");
    exit(EXIT_FAILURE);
  }
  int client[(long)limit.rlim_max];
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
  maxfd = listenfd;
  maxi = -1;
  for (i = 0; i < FD_SETSIZE; i++)
  {
    client[i] = -1;
  }
  FD_ZERO(&allset);
  FD_SET(listenfd, &allset);
  for (;;)
  {
    rset = allset;
    nready = select(maxfd+1, &rset, NULL, NULL, NULL);
    if (nready < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }
      perror("select");
      exit(EXIT_FAILURE);
    }
    
    if (FD_ISSET(listenfd, &rset))
    {
      clilen = sizeof(cliaddr);
      int connfd = accept(listenfd, (struct sockaddr *) &cliaddr, &clilen);
      if (connfd < 0)
      {
        if (errno == EINTR)
        {
          continue;
        }
        perror("accept");
        continue;
      }
      if (connfd >= FD_SETSIZE)
      {
        close(connfd);
        continue;
      }

      
      for (i = 0; i < FD_SETSIZE; i++)
      {
        if (client[i] < 0)
        {
          client[i] = connfd;
          break;
        }        
      }
      if (i == FD_SETSIZE)
      {
        close(connfd);
        fprintf(stderr, "Too many clients\n");
        continue;
      }
      FD_SET(connfd, &allset);
      if (connfd > maxfd)
      {
        maxfd = connfd;
      }
      if (i > maxi)
      {
        maxi = i;
      }
      if (--nready <= 0)
      {
        continue;
      }      
    }
    printf("iteration  = %d\n", iter);
    iter++;
      for (int k = 0; k <= maxi; k++)
      {
        printf("clint  fd  set index %d ->  value %d\n", k, client[k]);
      }
      
    for (int j = 0; j <= maxi; j++)
    {
      if ((sockfd = client[j])  < 0)
      {
        continue;
      }
      if (FD_ISSET(sockfd, &rset))
      {
        if ((n =  read(sockfd, buff, sizeof(buff))) == 0)
        {
          close(sockfd);
          FD_CLR(sockfd, &allset);
          client[j] = -1;
        }else if (n < 0)
        {
          if (errno != EINTR)
          {
          perror("read");
          close(sockfd);
          FD_CLR(sockfd, &allset);
          client[j] = -1;
          }
        } else
        {
            if (writen(sockfd, buff, n) != n) {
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
