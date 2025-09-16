#include "cdi_proxy_stub.h"
#include "CDL_temp.h"
#include "CDL_proxy.h"

int CDI_PROXY_STUB_Init(void)
{
    return 0;
}


void CDI_PROXY_STUB_Term(void)
{

}


int CDI_PROXY_STUB_Open(const char *name, int mode)
{
    return iCDIP_open(name, mode);
}


int CDI_PROXY_STUB_Close(int fd)
{
    return iCDIP_close(fd);
}


int CDI_PROXY_STUB_IoctlWait(int d, int request, void* p_arg)
{
    return iCDIP_ioctl_wait(d, request, p_arg);
}
