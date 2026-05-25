#include <stdio.h>
#include "socket_helpers.h"
#include <netinet/in.h>

int acceptNewConnection(int sockfd) {
  // accept new connection
  struct sockaddr_in client_addr = {};
  socklen_t addrlen = sizeof(client_addr);
  int connfd = accept(sockfd, (struct sockaddr *)&client_addr, &addrlen);

  if (connfd < 0) {
    printf("error accepting connection\n");
    return -1;
  }
  // ***

  setNonBlocking(connfd);

  return connfd;
}