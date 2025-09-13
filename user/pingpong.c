#include "kernel/types.h"
#include "kernel/stat.h"
#include "user.h"

int main(void){
  int c2f[2]; // child -> father
  int f2c[2]; // father -> child

  if (pipe(c2f) < 0 || pipe(f2c) < 0) {
    printf("pingpong: pipe failed\n");
    exit(1);
  }

  int pid = fork();
  if (pid < 0) {
    printf("pingpong: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    // child: read ping (parent pid) from f2c[0], then write pong (child pid) on c2f[1]
    close(f2c[1]); // close write end of parent->child
    close(c2f[0]); // close read end of child->parent

    int ppid = -1;
    if (read(f2c[0], &ppid, sizeof(ppid)) != sizeof(ppid)) {
      printf("child: read error\n");
      exit(1);
    }
    int self = getpid();
    // 格式："pid: received ping from pid father_pid"
    printf("%d: received ping from pid %d\n", self, ppid);

    int childpid = self;
    if (write(c2f[1], &childpid, sizeof(childpid)) != sizeof(childpid)) {
      printf("child: write error\n");
      exit(1);
    }

    close(f2c[0]);
    close(c2f[1]);
    exit(0);
  } else {
    // parent: write ping (parent pid) to child on f2c[1], then read pong (child pid) on c2f[0]
    close(f2c[0]); // close read end of parent->child
    close(c2f[1]); // close write end of child->parent

    int self = getpid();
    if (write(f2c[1], &self, sizeof(self)) != sizeof(self)) {
      printf("parent: write error\n");
      exit(1);
    }

    int childpid = -1;
    if (read(c2f[0], &childpid, sizeof(childpid)) != sizeof(childpid)) {
      printf("parent: read error\n");
      exit(1);
    }

    // 格式："pid: received pong from pid child_pid"
    printf("%d: received pong from pid %d\n", self, childpid);

    close(f2c[1]);
    close(c2f[0]);
    wait(0);
    exit(0);
  }
}
