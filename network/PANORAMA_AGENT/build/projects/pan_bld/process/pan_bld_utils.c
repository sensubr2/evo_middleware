#undef mprotect

#include <sys/mman.h>

int __valgrind_safe_mprotect(void *addr, size_t len, int prot);

int __valgrind_safe_mprotect(void *addr, size_t len, int prot)
{
    int retval;
    if (prot == PROT_READ | PROT_WRITE)
    {
        retval = mprotect(addr, len, PROT_READ | PROT_WRITE | PROT_EXEC);
    }
    else
    {
        retval = mprotect(addr, len, prot);
    }
    return retval;

}
