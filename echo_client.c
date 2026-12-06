#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
ssize_t readn(int fd, void *vptr, size_t n){
  size_t nleft;
  ssize_t nread;
  char *ptr;

  ptr = vptr;
  nleft = n;
  while (nleft>0)
  {
    if ((nread = read(fd,ptr,nleft)) < 0)
    {
      if (errno == EINTR)
      {
        nread = 0;
      }else  return(-1);      
    }else if (nread == 0)
    {
      break;
    }
    
    nleft -= nread;
    ptr += nread;
  }
  return (n-nleft);
}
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
int main(int argc, char const *argv[])
{
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == -1)
  {
    perror("socket");
    exit(EXIT_FAILURE);
  }
  struct sockaddr_in local_addr;
  socklen_t addrlen = sizeof(local_addr);
  struct sockaddr_in servaddr;
  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons(7000);
  char strptr[] = "127.0.0.1";
  int i;
  if ((i = inet_pton(AF_INET,strptr, &servaddr.sin_addr)) == 0)
  {
    fprintf(stderr, "Invalid IPv4 address\n");
    close(sockfd);
    exit(EXIT_FAILURE);
  }else if (i == -1)
  {
    perror("inet_pton");
    close(sockfd);
    exit(EXIT_FAILURE);
  }
  
  
  int confd = connect(sockfd,(struct sockaddr *)&servaddr, sizeof(servaddr));
  if (confd ==  -1)
  {
    perror("connect");
    close(sockfd);
    exit(EXIT_FAILURE);
  }
  getsockname(sockfd, (struct sockaddr *)&local_addr, &addrlen);
  char ip[INET_ADDRSTRLEN];

inet_ntop(AF_INET, &local_addr.sin_addr, ip, sizeof(ip));

fprintf(stderr, "Local IP: %s\n", ip);
fprintf(stderr, "Local port: %u\n", ntohs(local_addr.sin_port));
  fprintf(stderr, "successfully connected\n");
  
  char send_buffer[1024];
  char recv_buffer[1024];
  printf("Enter the message: ");
  ssize_t n;
  while ((n = read(STDERR_FILENO, send_buffer,  sizeof(send_buffer))) > 0)
  {  
  if (writen(sockfd,send_buffer,n) != n)
  {
    perror("writen");
    close(sockfd);
    exit(EXIT_FAILURE);
  }
  ssize_t nr =  readn(sockfd, recv_buffer, n);
  if (nr != n)
  {
    perror("readn error");
  }
  fwrite(recv_buffer, 1, nr, stdout);

  fflush(stdout);
}
close(sockfd);
  return 0;
}
