#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"

static char *basename(char *path) {
  char *p;
  for (p = path + strlen(path); p >= path && *p != '/'; p--) ;
  return p + 1;
}

static void dofind(char *path, char *target) {
  int fd;
  struct stat st;

  if ((fd = open(path, 0)) < 0) {
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }
  if (fstat(fd, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  if (st.type == T_FILE) {
    char *bn = basename(path);
    if (strcmp(bn, target) == 0) {
      printf("%s\n", path);
    }
    close(fd);
    return;
  }

  if (st.type == T_DIR) {
    char buf[512], *p;
    struct dirent de;

    if (strlen(path) + 1 + DIRSIZ + 1 > sizeof buf) {
      fprintf(2, "find: path too long\n");
      close(fd);
      return;
    }

    strcpy(buf, path);
    p = buf + strlen(buf);
    if (p == buf || *(p - 1) != '/') {
      *p++ = '/';
    }

    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
      if (de.inum == 0) continue;
      // form name
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;
      if (strcmp(p, ".") == 0 || strcmp(p, "..") == 0) continue;

      // stat this entry
      if (stat(buf, &st) < 0) {
        // skip unreadable entries
        continue;
      }

      if (st.type == T_FILE) {
        if (strcmp(p, target) == 0) {
          printf("%s\n", buf);
        }
      } else if (st.type == T_DIR) {
        // recurse
        dofind(buf, target);
      }
    }
    close(fd);
  }
}

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(2, "usage: find <path> <name>\n");
    exit(1);
  }

  // 保持相对路径前缀（例如传入 "." 时，匹配打印 "./..."）
  dofind(argv[1], argv[2]);
  exit(0);
}
