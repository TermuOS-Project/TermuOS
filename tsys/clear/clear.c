#include <unistd.h>
#include <string.h>

int main(void)
{
    const char *seq = "\f";
    write (1, seq, strlen(seq));
    return 0;
}
