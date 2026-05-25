#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>

#include "socket_helpers.h"

int setNonBlocking(int fd) {
  errno = 0;
  int flags = fcntl(fd, F_GETFL, 0);
  if (errno == EINVAL) {
    printf("F_GETFL not supported on this kernel, sorry this won't work");
    return -1;
  }

  flags |= O_NONBLOCK;

  errno = 0;
  fcntl(fd, F_SETFL, flags);
  if (errno) {
    printf("F_SETFL has failed");
    return -1;
  }
  return 0;
}


int createIpv4Socket() {
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == -1) {
    printf("error creating socket (socket syscall)");
    return -1;
  }

  int val = 1;
  int sockopt = setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));
  if (sockopt < 0) {
    printf("error setting socketopt: %s", strerror(errno));
    return -1;
  }
  return sockfd;
}