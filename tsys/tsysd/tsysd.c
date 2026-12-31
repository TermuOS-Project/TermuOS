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

#define WAIT_ANY    ((long)-1)
#define WAIT_NOHANG ((long)-2)

#define MAX_UNITS 16
#define NAME_MAX 64
#define PATH_MAX 128
#define LINE_MAX 160

#define CMD_PATH "/tmp/tsysd.cmd"

struct unit {
    char name[32];
    char exec[96];
    int enabled;
    int restart;
    long pid;
    int running;
};

static struct unit units[MAX_UNITS];
static int nunits;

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

static long wait_poll(void)
{
    return __syscall1(SYS_WAIT, WAIT_NOHANG);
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

static int parse_file(const char *path, struct unit *out)
{
    out->name[0] = '\0';
    out->exec[0] = '\0';
    out->enabled = 0;
    out->restart = 0;
    out->pid = 0;
    out->running = 0;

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
        line[j] = '\0';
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

static void load_units(void)
{
    static const char *files[] = {
        "/etc/service/tide.svc",
        "/etc/service/luna.svc",
        "/etc/service/hello.svc",
        0
    };

    nunits = 0;
    for (int i = 0; files[i] && nunits < MAX_UNITS; i++) {
        if (parse_file(files[i], &units[nunits]) == 0) {
            printf("tsysd: unit %s\n", units[nunits].name);
            nunits++;
        }
    }
    printf("tsysd: done loading\n");
}

static int start_unit(struct unit *u)
{
    printf("tsysd: starting %s (%s)\n", u->name, u->exec);
    long pid = spawn_path(u->exec);
    if (pid < 0) {
        printf("tsysd: spawn %s failed\n", u->name);
        u->running = 0;
        u->pid = 0;
        return -1;
    }
    u->pid = pid;
    u->running = 1;
    printf("tsysd: %s pid %ld\n", u->name, pid);
    return 0;
}

static void on_exit_code(long code)
{
    for (int i = 0; i < nunits; i++) {
        if (!units[i].running)
            continue;

        units[i].running = 0;
        units[i].pid = 0;
        printf("tsysd: %s exited %ld\n", units[i].name, code);

        int respawn = 0;
        if (units[i].restart == 2)
            respawn = 1;
        if (units[i].restart == 1 && code != 0)
            respawn = 1;
            
        if (respawn)
            start_unit(&units[i]);
        return;
    }
}

static void handle_ctl(void)
{
    int fd = open(CMD_PATH, O_RDONLY);
    if (fd < 0)
        return;

    char buf[128];
    long n = read(fd, buf, sizeof(buf) - 1);
    close(fd);

    fd = open(CMD_PATH, O_WRONLY | O_TRUNC);
    if (fd >= 0)
        close(fd);
    
    if (n <= 0)
        return;
    buf[n] = '\0';

    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r'))
        buf[--n] = '\0';

    if (buf[0] == '\0')
        return;

    char *p = buf;
    while (*p == ' ')
        p++;

    char cmd[16];
    int i = 0;
    while (*p && *p != ' ' && i < 15)
        cmd[i++] = *p++;
    cmd[i] = '\0';
    while (*p == ' ')
        p++;

    char name[32];
    i = 0;
    while (*p && *p != ' ' && *p != '\n' && i < 31)
        name[i++] = *p++;
    name[i] = '\0';

    if (str_eq(cmd, "start") && name[0]) {
        for (int u = 0; u < nunits; u++) {
            if (!str_eq(units[u].name, name))
                continue;
            if (units[u].running) {
                printf("tsysd: %s already running\n", name);
                return;
            }
            start_unit(&units[u]);
            return;
        }
        printf("tsysd: unknown unit %s\n", name);
    } else if (str_eq(cmd, "stop") && name[0]) {
        printf("tsysd: stop not implemented yet\n");
    }
}

int main(void)
{
    printf("tsysd: starting\n");
    load_units();

    for (int i = 0; i < nunits; i++) {
        if (units[i].enabled)
            start_unit(&units[i]);
    }

    for (;;) {
        long code = wait_poll();
        if (code != (long)-1)
            on_exit_code(code);

        handle_ctl();
    }

    return 0;
}
