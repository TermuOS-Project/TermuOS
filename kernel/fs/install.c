#include "Kernel.h"

extern volatile struct limine_module_request module_request;

static int ends_with(const char *s, const char *suf)
{
    if (!s || !suf)
        return 0;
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

static const char *basename_path(const char *path)
{
    const char *b = path;
    for (const char *p = path; *p; p++)
        if (*p == '/')
            b = p + 1;
    return b;
}

int install_bin_from_modules(void)
{
    if (!module_request.response) {
        kprintf("install: no modules\n");
        return -1;
    }

    vfs_mkdir("/bin");
    vfs_mkdir("/etc");
    vfs_mkdir("/etc/service");

    int n = 0;
    for (uint64_t i = 0; i < module_request.response->module_count; i++) {
        struct limine_file *f = module_request.response->modules[i];
        if (!f || !f->path || !f->address || f->size == 0)
            continue;

        const char *base = basename_path(f->path);
        
        /* service units */
        if (ends_with(f->path, ".svc") || ends_with(base, ".svc")) {
            char dest[96];
            dest[0] = '/'; dest[1] = 'e'; dest[2] = 't'; dest[3] = 'c'; dest[4] = '/';
            dest[5] = 's'; dest[6] = 'e'; dest[7] = 'r'; dest[8] = 'v'; dest[9] = 'i';
            dest[10] = 'c'; dest[11] = 'e'; dest[12] = '/';
            int j = 13;
            for (int k = 0; base[k] && j < 95; k++)
                dest[j++] = base[k];
            dest[j] = '\0';

            int fd = vfs_open(dest, O_WRONLY | O_CREAT | O_TRUNC);
            if (fd < 0) {
                kprintf("install: open %s failed\n", dest);
                continue;
            }
            const uint8_t *p = (const uint8_t *)f->address;
            uint64_t left = f->size;
            while (left) {
                size_t chunk = left > 4096 ? 4096 : (size_t)left;
                int w = vfs_write(fd, p, chunk);
                if (w <= 0)
                    break;
                p += w;
                left -= (uint64_t)w;
            }
            vfs_close(fd);
            if (left == 0)
                kprintf("install: %s (%u bytes)\n", dest, (uint32_t)f->size);
            continue;
        }
        
        if (!ends_with(f->path, ".tsys"))
            continue;

        char dest[96];
        /* "/bin/" + base */
        dest[0] = '/'; dest[1] = 'b'; dest[2] = 'i'; dest[3] = 'n'; dest[4] = '/';
        int j = 5;
        for (int k = 0; base[k] && j < 95; k++)
            dest[j++] = base[k];
        dest[j] = '\0';

        int fd = vfs_open(dest, O_WRONLY | O_CREAT | O_TRUNC);
        if (fd < 0) {
            kprintf("install: open %s failed\n", dest);
            continue;
        }

        const uint8_t *p = (const uint8_t *)f->address;
        uint64_t left = f->size;
        while (left) {
            size_t chunk = left > 4096 ? 4096 : (size_t)left;
            int w = vfs_write(fd, p, chunk);
            if (w <= 0) {
                kprintf("install: write %s failed\n", dest);
                break;
            }
            p += w;
            left -= (uint64_t)w;
        }
        vfs_close(fd);

        if (left == 0) {
            kprintf("install: %s (%u bytes)\n", dest, (uint32_t)f->size);
            n++;
        }
    }

    kprintf("install: %d binaries\n", n);
    return n > 0 ? 0 : -1;
}

static int bin_is_empty(void)
{
    int fd = vfs_open("/bin", O_RDONLY);
    if (fd < 0)
        return 1;

    char name[VFS_NAME_MAX];
    int any = 0;
    for (uint32_t i = 0; i < 64; i++) {
        if (vfs_readdir(fd, i, name) != 0)
            break;
        if (name[0] == '.')
            continue;
        any = 1;
        break;
    }
    vfs_close(fd);
    return !any;
}

int install_bin_if_needed(void)
{
    if (!bin_is_empty()) {
        kprintf("install: /bin already populated, skip\n");
        return 0;
    }
    kprintf("install: /bin empty - installing from ISO modules\n");
    return install_bin_from_modules();
}
