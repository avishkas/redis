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

#include "connection.h"
#include "cmd_executor.h"
#include "socket_helpers.h"


typedef enum {
  WAITING,
  PROCESSING,
  WRITING,
} ConnectionState;

const int MAX_MESSAGE_SIZE = 4028;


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

char* captureCmd(int clientFd, u_int32_t cmdSize) {
  char* buf = (char*)malloc(cmdSize * sizeof(char));
  readAll(clientFd, buf, cmdSize);
  printf("client said: %s\n", buf);
  return 0;
}

u_int32_t getCmdSize(int clientFd) {
  u_int32_t size = 0;
  ssize_t n = read(clientFd, &size, sizeof(u_int32_t));
  if (n != 4) {
    printf("couldn't read msg size, n = %ld - %s", n, strerror(errno));
    return -1;
  }
  return size;
}

int main(void) {
  setbuf(stdout, NULL);;

  int sockfd = createIpv4Socket();
  if (sockfd < 1) {
    printf("error creating socket: %d\n", sockfd);
    return -1;
  }
  printf("created binding socket: %d\n", sockfd);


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
  struct pollfd pfds[100];
  Conn conns[100];

  // the first entry will be fd used for accepting new connections
  // Conn bindConn =
  conns[0] = (Conn) {.fd = sockfd, .connState = WAITING};
  pfds[0] = (struct pollfd) {.fd = sockfd, .events = POLLIN};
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

    int rval = poll(pfds, currConns, 2000);
    if (rval == -1) {
      printf("poll returned error\n");
      continue;
    }
    // if (rval == 0) {
    //   printf("poll timeout\n");
    //   continue;
    // }

    // 1. process any data on pre-existing connections
    for (int i = 1; i < currConns; i++) {
      if (pfds[i].revents & POLLIN) {
        if (conns[i].connState == WAITING) {
          // data to be read and no previous cmd is running
          int connfd = pfds[i].fd;

          printf("processing data on fd: %d\n", connfd);
          // conns[i].connState == PROCESSING;
          u_int32_t cmdSize = getCmdSize(connfd);
          char *cmd = captureCmd(connfd, cmdSize);
          executeCmd(cmdSize, cmd);

          // TODO write back response to client
        } else if(conns[i].connState == PROCESSING) {
          // this connection already has data that is being processed, do not read for now
          printf("data received but connection");
        }

        // TODO: implement connection closure
        // close(connfd);
      }
    }

    // 2. accept any new connections if available
    if (pfds[0].revents & POLLIN) {
      int newConnFd = acceptNewConnection(sockfd);
      printf("accepted connection on fd: %d\n", newConnFd);
      conns[currConns] = (Conn) {.fd = newConnFd, .connState = WAITING};
      pfds[currConns] = (struct pollfd) {.fd = newConnFd, .events = POLLIN};;
      currConns += 1;
    }

  }
  return 0;
}
