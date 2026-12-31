#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <syscall.h>

#ifndef SYS_READDIR
#define SYS_READDIR 63
#endif
#ifndef SYS_SPAWN
#define SYS_SPAWN 57
#endif
#ifndef SYS_WAIT
#define SYS_WAIT 61
#endif

#ifndef O_RDONLY
#define O_RDONLY 0x01
#endif

#define NAME_MAX 64
#define PATH_MAX 128
#define LINE_MAX 160

struct svc {
    char name[32];
    char exec[96];
    char args[64];
    int enabled;
    int restart; /* 0=no 1=on-failure 2=always */
};

static int str_eq(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void str_cpy(char *d, const char *s, int max)
{
    int i = 0;
    while (s[i] && i < max - 1) {
        d[i] = s[i];
        i++;
    }
    d[i] = '\0';
}

static int ends_with(const char *s, const char *suf)
{
    int ls = 0, lt = 0;
    while (s[ls])
        ls++;
    while (suf[lt])
        lt++;
    if (lt > ls)
        return 0;
    for (int i = 0; i < lt; i++)
        if (s[ls - lt + i] != suf[i])
            return 0;
    return 1;
}

static long readdir_at(int fd, unsigned long idx, char *name)
{
    name[0] = '\0';
    return __syscall3(SYS_READDIR, (long)fd, (long)idx, (long)name);
}

static long spawn_path(const char *path)
{
    return __syscall3(SYS_SPAWN, (long)path, 0, 0);
}

static long wait_pid(long pid)
{
    return __syscall1(SYS_WAIT, pid);
}

static void trim(char *s)
{
    int n = 0;
    while (s[n])
        n++;
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' '))
        s[--n] = '\0';
    int i = 0;
    while (s[i] == ' ' || s[i] == '\t')
        i++;
    if (i) {
        int j = 0;
        while (s[i])
            s[j++] = s[i++];
        s[j] = '\0';
    }
}

static int parse_file(const char *path, struct svc *out)
{
    out->name[0] = '\0';
    out->exec[0] = '\0';
    out->args[0] = '\0';
    out->enabled = 0;
    out->restart = 0;

    int fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;

    char buf[512];
    long n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n < 0)
        return -1;
    buf[n] = '\0';

    char line[LINE_MAX];
    int i = 0;
    while (buf[i]) {
        int j = 0;
        while (buf[i] && buf[i] != '\n' && j < LINE_MAX - 1)
            line[j++] = buf[i++];
        line[i] = '\0';
        if (buf[i] == '\n')
            i++;

        trim(line);
        if (line[0] == '\0' || line[0] == '#')
            continue;

        char *eq = line;
        while (*eq && *eq != '=')
            eq++;
        if (*eq != '=')
            continue;
        *eq = '\0';
        char *key = line;
        char *val = eq + 1;
        trim(key);
        trim(val);

        if (str_eq(key, "name"))
            str_cpy(out->name, val, (int)sizeof out->name);
        else if (str_eq(key, "exec"))
            str_cpy(out->exec, val, (int)sizeof out->exec);
        else if (str_eq(key, "args"))
            str_cpy(out->args, val, (int)sizeof out->args);
        else if (str_eq(key, "enabled"))
            out->enabled = (val[0] == '1');
        else if (str_eq(key, "restart")) {
            if (str_eq(val, "always"))
                out->restart = 2;
            else if (str_eq(val, "on-failure"))
                out->restart = 1;
            else
                out->restart = 0;
        }
    }

    if (out->name[0] == '\0' || out->exec[0] == '\0')
        return -1;
    return 0;
}

static int load_by_name(const char *name, struct svc *out)
{
    char path[PATH_MAX];
    /* /etc/service/<name>.svc */
    const char *pre = "/etc/service/";
    int j = 0;
    for (int i = 0; pre[i] && j < PATH_MAX - 1; i++)
        path[j++] = pre[i];
    for (int i = 0; name[i] && j < PATH_MAX - 5; i++)
        path[j++] = name[i];
    path[j++] = '.';
    path[j++] = 's';
    path[j++] = 'v';
    path[j++] = 'c';
    path[j] = '\0';
    return parse_file(path, out);
}

static int cmd_list(void)
{
    int fd = open("/etc/service", O_RDONLY);
    if (fd < 0) {
        printf("service: cannot open /etc/service\n");
        return 1;
    }

    printf("NAME            ENABLED  EXEC\n");
    for (unsigned long i = 0; i < 64; i++) {
        char name[NAME_MAX];
        if (readdir_at(fd, i, name) < 0)
            break;
        if (name[0] == '\0')
            break;
        if (name[0] == '.')
            continue;
        if (!ends_with(name, ".svc"))
            continue;

        char path[PATH_MAX];
        const char *pre = "/etc/service/";
        int j = 0;
        for (int k = 0; pre[k]; k++)
            path[j++] = pre[k];
        for (int k = 0; name[k] && j < PATH_MAX - 1; k++)
            path[j++] = name[k];
        path[j] = '\0';

        struct svc s;
        if (parse_file(path, &s) != 0)
            continue;

        printf("%s %s %s\n",
               s.name,
               s.enabled ? "yes" : "no",
               s.exec);
    }
    close(fd);
    return 0;
}

static int cmd_start(const char *name)
{
    int fd = open("/tmp/tsysd.cmd", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) {
        printf("service: cannot write /tmp/tsysd.cmd (is tsysd up?)\n");
        return 1;
    }

    char line[64];
    const char *pre = "start ";
    int j = 0;
    for (int i = 0; pre[i]; i++)
        line[j++] = pre[i];
    for (int i = 0; name[i] && j < 62; i++)
        line[j++] = name[i];
    line[j++] = '\n';

    write(fd, line, (size_t)j);
    close(fd);

    printf("service: requested start %s\n", name);
    return 0;
}

static void usage(void)
{
    printf("usage: service list\n");
    printf("       service start <name>\n");
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        usage();
        return 1;
    }

    if (str_eq(argv[1], "list"))
        return cmd_list();

    if (str_eq(argv[1], "start")) {
        if (argc < 3) {
            usage();
            return 1;
        }
        return cmd_start(argv[2]);
    }

    usage();
    return 1;
}
