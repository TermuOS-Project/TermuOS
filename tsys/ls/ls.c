#include <unistd.h>
#include <syscall.h>
#include <string.h>
#include <stdio.h>

#ifndef SYS_READDIR
#define SYS_READDIR 63
#endif

#define NAME_MAX 64

static long readdir_at(int fd, unsigned long idx, char *name, size_t n)
{
    if (n < 2)
        return -1;
    name[0] = '\0';
    return __syscall3(SYS_READDIR, (long)fd, (long)idx, (long)name);
}

static int list_dir(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        printf("ls: cannot open %s\n", path);
        return 1;
    }

    for (unsigned long i = 0; i < 512; i++) {
        char name[NAME_MAX];
        long r = readdir_at(fd, i, name, sizeof name);
        if (r < 0)  
            break;
        if (name[0] == '\0')
            break;
        printf("%s\n", name);
    }

    close(fd);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return list_dir("/");

    int rc = 0;
    for (int i = 1; i < argc; i++) {
        if (argc > 2)
            printf("%s:\n", argv[i]);
        if (list_dir(argv[i]) != 0)
            rc = 1;
    }
    return rc;
}
