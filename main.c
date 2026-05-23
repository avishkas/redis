#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "socket_helpers.c"


typedef enum {
  WAITING,
  READING,
  WRITING,
} ConnectionState;


typedef struct {
  int fd;
  ConnectionState connState;
  u_int32_t msgSize;
  char cmd[512];
} Conn;


int readAll(int clientFd, char *buf, u_int32_t size) {
  printf("===== msg size: %d =====\n", size);
  while (size > 0) {
    ssize_t n = read(clientFd, buf, size);
    if (n > size) {
      printf("error reading from client: %s", strerror(errno));
      return -1;
    }
    size -= n;
    buf += n;
  }
  if (size > 0) {
    printf("expected larger msg from client");
    return -1;
  }
  return 0;
}

int processRequest(int clientFd) {
  u_int32_t size = 0;
  ssize_t n = read(clientFd, &size, sizeof(u_int32_t));

  char* buf = (char*)malloc(size * sizeof(char));
  readAll(clientFd, buf, size);
  printf("client said: %s\n", buf);
  return 0;
}

int main(void) {
  setbuf(stdout, NULL);;

  int sockfd = createIpv4Socket();
  if (sockfd < 1) {
    printf("error creating socket: %d\n", errno);
    return -1;
  }


  int rval = setNonBlocking(sockfd);
  if (rval < 0) {
    printf("could not set connection accept fd to non-blocking\n");
    return -1;
  }
  
  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = ntohs(9000);
  addr.sin_addr.s_addr = ntohl(0); // wildcard address 0.0.0.0
  int rv = bind(sockfd, (struct sockaddr *)&addr, sizeof(addr));
  if (rv) {
    printf("error binding to socket: %s\n", strerror(errno));
    return -1;
  }
  
  // Listen
  rv = listen(sockfd, SOMAXCONN);
  if (rv < 0) {
    printf("error listening to socket: %s\n", strerror(errno));
    return -1;
  }

  printf("starting event loop\n");

  // Event Loop
  struct pollfd *pfds[100];
  Conn *conns[100];

  // the first entry will be fd used for accepting new connections
  Conn *bindConn = {sockfd, WAITING};
  struct pollfd *bindPfd = {sockfd, POLLIN};
  conns[0] = bindConn;
  pfds[0] = bindPfd;
  nfds_t currConns = 1;

  while (true) {
    /*
    Event loop works as such:

    WAITING connection
    1. retrieve message if POLLIN size and any remaining available messages - probalby should have some last message time
    2. if message is of size, then set to WRITING
    3. if message < size, set to READING

    READING connection
    1. retrieve message if POLLIN
    2. set to READING or WRITING if full message received

    WRITING connection
    1. Proces command and write back message
    2. set to WAITING if full message written
    2. if only partial message was written, keep state as WRITING
    */

    int rval = poll(pfds, currConns, 1000);
    if (rval == -1) {
      printf("poll returned error\n");
      continue;
    }

    for (int i = 1; i < currConns; i++) {
      if (pfds[i]->revents & POLLIN) {
        // there is data to read
        if (conns[i]->connState == READING) {
          // this connection is READING data

        }
      }
      
    }

    // accept any new connections if available
    if (pfds[0]->revents & POLLIN) {
      int newConnFd = acceptNewConnection(sockfd);
      struct pollfd *newPfd = {newConnFd, POLLIN};
      Conn *newConnEntry = {newConnFd, WAITING};

      pfds[currConns] = newPfd;
      conns[currConns] = newConnEntry;
      currConns += 1; 
    }

    // printf("\naccepted connection on fd: %d\n", connfd);
    // processRequest(connfd);
    // close(connfd);
  }
  return 0;
}
